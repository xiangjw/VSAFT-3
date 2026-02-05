#include "Random3D.h"
#include <stdexcept>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Random3D::Random3D(int n_size, double dx, double dy, double dz,
                   double correlation_length_x,
                   double correlation_length_y,
                   double correlation_length_z,
                   double variance)
#ifdef USE_FFTW
    : m_N(n_size),
      m_dx(dx),
      m_dy(dy),
      m_dz(dz),
      m_correlationLengthX(correlation_length_x),
      m_correlationLengthY(correlation_length_y),
      m_correlationLengthZ(correlation_length_z),
      m_variance(variance)
#endif
{
#ifdef USE_FFTW
    // Validate input parameters
    if (m_N <= 0 || (m_N & (m_N - 1)) != 0) {
        throw std::invalid_argument("Grid size must be a positive power of 2");
    }
    
    if (m_dx <= 0.0 || m_dy <= 0.0 || m_dz <= 0.0) {
        throw std::invalid_argument("Grid spacing must be positive");
    }
    
    if (m_correlationLengthX <= 0.0 || m_correlationLengthY <= 0.0 || m_correlationLengthZ <= 0.0) {
        throw std::invalid_argument("Correlation lengths must be positive");
    }
    
    if (m_variance < 0.0) {
        throw std::invalid_argument("Variance must be non-negative");
    }
    
    // Allocate FFTW buffers
    allocateBuffers();
#else
    throw std::runtime_error("Random3D requires FFTW support (compile with USE_FFTW)");
#endif
}

Random3D::~Random3D() {
#ifdef USE_FFTW
    freeBuffers();
#endif
}

#ifdef USE_FFTW

void Random3D::allocateBuffers() {
    const size_t total_size = getTotalSize();
    
    // Allocate frequency domain buffer (complex)
    m_frequencyBuffer = fftw_alloc_complex(total_size);
    if (!m_frequencyBuffer) {
        throw std::bad_alloc();
    }
    
    // Allocate spatial domain buffer (real)
    m_spatialBuffer = fftw_alloc_real(total_size);
    if (!m_spatialBuffer) {
        fftw_free(m_frequencyBuffer);
        m_frequencyBuffer = nullptr;
        throw std::bad_alloc();
    }
}

void Random3D::freeBuffers() {
    if (m_plan) {
        fftw_destroy_plan(m_plan);
        m_plan = nullptr;
    }
    
    if (m_frequencyBuffer) {
        fftw_free(m_frequencyBuffer);
        m_frequencyBuffer = nullptr;
    }
    
    if (m_spatialBuffer) {
        fftw_free(m_spatialBuffer);
        m_spatialBuffer = nullptr;
    }
}

double Random3D::spectrumGaussian(double kx, double ky, double kz) const {
    // Anisotropic Gaussian spectrum with different correlation scales
    // 3D Fourier Transform of Gaussian Covariance:
    // S(k) = (variance * scale_x * scale_y * scale_z / (8 * pi^1.5)) * 
    //        exp(-(kx^2*scale_x^2 + ky^2*scale_y^2 + kz^2*scale_z^2) / 4)
    
    const double kx_scaled = kx * m_correlationLengthX;
    const double ky_scaled = ky * m_correlationLengthY;
    const double kz_scaled = kz * m_correlationLengthZ;
    
    const double scale_product = m_correlationLengthX * 
                                 m_correlationLengthY * 
                                 m_correlationLengthZ;
    
    const double factor = m_variance * scale_product / (8.0 * std::pow(M_PI, 1.5));
    const double exponent = -(kx_scaled*kx_scaled + 
                              ky_scaled*ky_scaled + 
                              kz_scaled*kz_scaled) / 4.0;
    
    return factor * std::exp(exponent);
}

double Random3D::spectrumExponential(double kx, double ky, double kz) const {
    // Anisotropic Exponential spectrum
    // Approximation for anisotropic case using directional scaling
    
    const double kx_scaled = kx * m_correlationLengthX;
    const double ky_scaled = ky * m_correlationLengthY;
    const double kz_scaled = kz * m_correlationLengthZ;
    
    const double k2_scaled = kx_scaled*kx_scaled + 
                            ky_scaled*ky_scaled + 
                            kz_scaled*kz_scaled;
    
    const double scale_product = m_correlationLengthX * 
                                 m_correlationLengthY * 
                                 m_correlationLengthZ;
    
    const double denominator = std::pow(1.0 + k2_scaled, 2.0);
    
    return m_variance * 8.0 * scale_product / denominator;
}

double Random3D::spectrumSpherical(double kx, double ky, double kz) const {
    // Anisotropic Spherical spectrum
    // Transform to isotropic equivalent using geometric mean
    
    const double kx_scaled = kx * m_correlationLengthX;
    const double ky_scaled = ky * m_correlationLengthY;
    const double kz_scaled = kz * m_correlationLengthZ;
    
    const double k_scaled = std::sqrt(kx_scaled*kx_scaled + 
                                     ky_scaled*ky_scaled + 
                                     kz_scaled*kz_scaled);
    
    if (k_scaled < 1e-10) {
        return m_variance * m_correlationLengthX * 
                           m_correlationLengthY * 
                           m_correlationLengthZ;
    }
    
    const double sin_k = std::sin(k_scaled);
    const double cos_k = std::cos(k_scaled);
    const double k2 = k_scaled * k_scaled;
    const double k3 = k2 * k_scaled;
    
    const double numerator = 3.0 * (sin_k - k_scaled * cos_k);
    const double scale_product = m_correlationLengthX * 
                                 m_correlationLengthY * 
                                 m_correlationLengthZ;
    
    return m_variance * scale_product * std::pow(numerator / k3, 2.0);
}

double Random3D::calculateSpectrum(double kx, double ky, double kz) const {
    switch (m_model) {
        case CorrelationModel::Gaussian:
            return spectrumGaussian(kx, ky, kz);
        case CorrelationModel::Exponential:
            return spectrumExponential(kx, ky, kz);
        case CorrelationModel::Spherical:
            return spectrumSpherical(kx, ky, kz);
        default:
            return spectrumGaussian(kx, ky, kz);
    }
}

std::vector<double> Random3D::generate(unsigned int seed) {
    // Initialize random number generator
    if (seed == 0) {
        std::random_device rd;
        m_generator.seed(rd());
    } else {
        m_generator.seed(seed);
    }
    
    std::normal_distribution<double> dist(0.0, 1.0);
    
    const size_t total_size = getTotalSize();
    
    // Step 1: Generate frequency domain (white noise * sqrt(spectrum))
    for (int i = 0; i < m_N; ++i) {
        for (int j = 0; j < m_N; ++j) {
            for (int k = 0; k < m_N; ++k) {
                // Calculate wavenumber components (handle FFT periodicity)
                const double kx_idx = (i > m_N / 2) ? (i - m_N) : i;
                const double ky_idx = (j > m_N / 2) ? (j - m_N) : j;
                const double kz_idx = (k > m_N / 2) ? (k - m_N) : k;
                
                // Calculate wavenumber components in physical units
                const double kx = 2.0 * M_PI * kx_idx / (m_N * m_dx);
                const double ky = 2.0 * M_PI * ky_idx / (m_N * m_dy);
                const double kz = 2.0 * M_PI * kz_idx / (m_N * m_dz);
                
                // Calculate spectral density and amplitude (anisotropic)
                const double S = std::sqrt(calculateSpectrum(kx, ky, kz));
                
                // Linear index for 3D array [i][j][k]
                const size_t idx = (static_cast<size_t>(i) * m_N + j) * m_N + k;
                
                // Generate complex white noise scaled by spectrum
                m_frequencyBuffer[idx][0] = dist(m_generator) * S; // Real part
                m_frequencyBuffer[idx][1] = dist(m_generator) * S; // Imaginary part
            }
        }
    }
    
    // Step 2: Transform to spatial domain (inverse FFT)
    m_plan = fftw_plan_dft_c2r_3d(m_N, m_N, m_N, 
                                   m_frequencyBuffer, 
                                   m_spatialBuffer, 
                                   FFTW_ESTIMATE);
    
    if (!m_plan) {
        throw std::runtime_error("Failed to create FFTW plan");
    }
    
    fftw_execute(m_plan);
    
    // Step 3: Normalize (FFTW doesn't scale by 1/N)
    const double scale_factor = 1.0 / static_cast<double>(total_size);
    std::vector<double> result(total_size);
    
    for (size_t i = 0; i < total_size; ++i) {
        result[i] = m_spatialBuffer[i] * scale_factor;
    }
    
    // Clean up plan (buffers are reused)
    fftw_destroy_plan(m_plan);
    m_plan = nullptr;
    
    return result;
}

#else // !USE_FFTW

std::vector<double> Random3D::generate(unsigned int) {
    throw std::runtime_error("Random3D requires FFTW support (compile with USE_FFTW)");
}

#endif
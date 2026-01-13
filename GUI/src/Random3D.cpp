#include "Random3D.h"
#include <stdexcept>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Random3D::Random3D(int n_size, double dx, double dy, double dz,
                   double correlation_length, double variance)
#ifdef USE_FFTW
    : m_N(n_size),
      m_dx(dx),
      m_dy(dy),
      m_dz(dz),
      m_correlationLength(correlation_length),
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
    
    if (m_correlationLength <= 0.0) {
        throw std::invalid_argument("Correlation length must be positive");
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

double Random3D::spectrumGaussian(double k_mag) const {
    // 3D Fourier Transform of Gaussian Covariance:
    // S(k) = (variance * scale^3 / (8 * pi^1.5)) * exp(-(k^2 * scale^2) / 4)
    const double scale3 = std::pow(m_correlationLength, 3.0);
    const double factor = m_variance * scale3 / (8.0 * std::pow(M_PI, 1.5));
    const double exponent = -std::pow(k_mag * m_correlationLength, 2.0) / 4.0;
    return factor * std::exp(exponent);
}

double Random3D::spectrumExponential(double k_mag) const {
    // 3D Fourier Transform of Exponential Covariance:
    // S(k) = variance * 8 * scale^3 / ((1 + k^2 * scale^2)^2)
    const double scale3 = std::pow(m_correlationLength, 3.0);
    const double k_scaled = k_mag * m_correlationLength;
    const double denominator = std::pow(1.0 + k_scaled * k_scaled, 2.0);
    return m_variance * 8.0 * scale3 / denominator;
}

double Random3D::spectrumSpherical(double k_mag) const {
    // Simplified spherical model spectrum
    const double kr = k_mag * m_correlationLength;
    if (kr < 1e-10) {
        return m_variance * std::pow(m_correlationLength, 3.0);
    }
    
    const double sin_kr = std::sin(kr);
    const double cos_kr = std::cos(kr);
    const double kr2 = kr * kr;
    const double kr3 = kr2 * kr;
    
    const double numerator = 3.0 * (sin_kr - kr * cos_kr);
    return m_variance * std::pow(m_correlationLength, 3.0) * std::pow(numerator / kr3, 2.0);
}

double Random3D::calculateSpectrum(double k_mag) const {
    switch (m_model) {
        case CorrelationModel::Gaussian:
            return spectrumGaussian(k_mag);
        case CorrelationModel::Exponential:
            return spectrumExponential(k_mag);
        case CorrelationModel::Spherical:
            return spectrumSpherical(k_mag);
        default:
            return spectrumGaussian(k_mag);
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
                const double kx = (i > m_N / 2) ? (i - m_N) : i;
                const double ky = (j > m_N / 2) ? (j - m_N) : j;
                const double kz = (k > m_N / 2) ? (k - m_N) : k;
                
                // Calculate wavenumber magnitude
                const double k_mag_x = 2.0 * M_PI * kx / (m_N * m_dx);
                const double k_mag_y = 2.0 * M_PI * ky / (m_N * m_dy);
                const double k_mag_z = 2.0 * M_PI * kz / (m_N * m_dz);
                const double k_mag = std::sqrt(k_mag_x * k_mag_x + 
                                               k_mag_y * k_mag_y + 
                                               k_mag_z * k_mag_z);
                
                // Calculate spectral density and amplitude
                const double S = std::sqrt(calculateSpectrum(k_mag));
                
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
#pragma once

#ifdef USE_FFTW
    #include <fftw/fftw3.h>  // Intel MKL FFTW wrapper
#endif

#include <vector>
#include <memory>
#include <random>

/// @brief 3D Random Field Generator using FFT-based spectral method
/// @details Generates spatially correlated random fields in 3D using
///          the spectral synthesis method with Intel MKL FFTW for efficient FFT computation.
///          Based on Gutjahr (1989) and Dietrich (1993) algorithms.
class Random3D {
public:
    /// @brief Construct a 3D random field generator
    /// @param n_size Grid size (must be power of 2 for optimal FFT performance)
    /// @param dx Grid spacing in x-direction (meters)
    /// @param dy Grid spacing in y-direction (meters)
    /// @param dz Grid spacing in z-direction (meters)
    /// @param correlation_length Correlation length (meters)
    /// @param variance Target variance of the field
    Random3D(int n_size, double dx, double dy, double dz, 
             double correlation_length, double variance);
    
    /// @brief Destructor
    ~Random3D();
    
    // Delete copy constructor and assignment operator
    Random3D(const Random3D&) = delete;
    Random3D& operator=(const Random3D&) = delete;
    
    /// @brief Generate a new random field
    /// @param seed Random seed (0 for random device seed)
    /// @return 3D field data in row-major order [z][y][x]
    std::vector<double> generate(unsigned int seed = 0);
    
    /// @brief Get the grid size
    /// @return Number of grid points in each dimension
    int getGridSize() const { return m_N; }
    
    /// @brief Get total number of points
    /// @return N * N * N
    size_t getTotalSize() const { return static_cast<size_t>(m_N) * m_N * m_N; }
    
    /// @brief Get grid spacing
    void getSpacing(double& dx, double& dy, double& dz) const {
        dx = m_dx;
        dy = m_dy;
        dz = m_dz;
    }
    
    /// @brief Get correlation length
    /// @return Correlation length in meters
    double getCorrelationLength() const { return m_correlationLength; }
    
    /// @brief Get target variance
    /// @return Target variance
    double getVariance() const { return m_variance; }
    
    /// @brief Set correlation model type
    enum class CorrelationModel {
        Gaussian,      ///< Gaussian covariance model (default)
        Exponential,   ///< Exponential covariance model
        Spherical      ///< Spherical covariance model
    };
    
    /// @brief Set the correlation model
    /// @param model Correlation model type
    void setCorrelationModel(CorrelationModel model) { m_model = model; }

private:
#ifdef USE_FFTW
    /// @brief Calculate spectral density function based on covariance model
    /// @param k_mag Wavenumber magnitude
    /// @return Spectral density value
    double calculateSpectrum(double k_mag) const;
    
    /// @brief Gaussian covariance spectrum (Fourier transform)
    double spectrumGaussian(double k_mag) const;
    
    /// @brief Exponential covariance spectrum (Fourier transform)
    double spectrumExponential(double k_mag) const;
    
    /// @brief Spherical covariance spectrum (Fourier transform)
    double spectrumSpherical(double k_mag) const;
    
    /// @brief Allocate FFTW buffers
    void allocateBuffers();
    
    /// @brief Free FFTW buffers
    void freeBuffers();
    
    // Grid parameters
    int m_N;                    ///< Grid size (N x N x N)
    double m_dx, m_dy, m_dz;    ///< Grid spacing
    double m_correlationLength; ///< Correlation length (scale)
    double m_variance;          ///< Target variance
    
    // Correlation model
    CorrelationModel m_model = CorrelationModel::Gaussian;
    
    // FFTW buffers
    fftw_complex* m_frequencyBuffer = nullptr;
    double* m_spatialBuffer = nullptr;
    fftw_plan m_plan = nullptr;
    
    // Random number generator
    std::mt19937 m_generator;
#endif
};
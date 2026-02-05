#pragma once

#include <fftw3_mkl.h>  // MKL's FFTW3 interface

#include <vector>
#include <memory>
#include <random>

/// @brief 3D Random Field Generator using FFT-based spectral method
/// @details Generates spatially correlated random fields in 3D using
///          the spectral synthesis method with Intel MKL FFTW interface.
///          Based on Gutjahr (1989) and Dietrich (1993) algorithms.
///          Supports anisotropic correlation (different scales in X, Y, Z).
class Random3D {
public:
    /// @brief Correlation model type
    enum class CorrelationModel {
        Gaussian,      ///< Gaussian covariance model (default)
        Exponential,   ///< Exponential covariance model
        Spherical      ///< Spherical covariance model
    };

    /// @brief Construct a 3D random field generator with anisotropic correlation
    /// @param n_size Grid size (must be power of 2 for optimal FFT performance)
    /// @param dx Grid spacing in x-direction (meters)
    /// @param dy Grid spacing in y-direction (meters)
    /// @param dz Grid spacing in z-direction (meters)
    /// @param correlation_length_x Correlation length in X direction (meters)
    /// @param correlation_length_y Correlation length in Y direction (meters)
    /// @param correlation_length_z Correlation length in Z direction (meters)
    /// @param variance Target variance of the field
    Random3D(int n_size, double dx, double dy, double dz, 
             double correlation_length_x,
             double correlation_length_y,
             double correlation_length_z,
             double variance);
    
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
    int getGridSize() const { return m_N; }
    
    /// @brief Get total number of points
    size_t getTotalSize() const { return static_cast<size_t>(m_N) * m_N * m_N; }
    
    /// @brief Get grid spacing
    void getSpacing(double& dx, double& dy, double& dz) const {
        dx = m_dx;
        dy = m_dy;
        dz = m_dz;
    }
    
    /// @brief Get correlation lengths
    void getCorrelationLengths(double& corrX, double& corrY, double& corrZ) const {
        corrX = m_correlationLengthX;
        corrY = m_correlationLengthY;
        corrZ = m_correlationLengthZ;
    }
    
    /// @brief Get target variance
    double getVariance() const { return m_variance; }
    
    /// @brief Set the correlation model
    void setCorrelationModel(CorrelationModel model) { m_model = model; }

private:
    /// @brief Calculate spectral density function based on covariance model
    /// @param kx, ky, kz Wavenumber components
    double calculateSpectrum(double kx, double ky, double kz) const;
    
    /// @brief Gaussian covariance spectrum (Fourier transform) - anisotropic
    double spectrumGaussian(double kx, double ky, double kz) const;
    
    /// @brief Exponential covariance spectrum - anisotropic
    double spectrumExponential(double kx, double ky, double kz) const;
    
    /// @brief Spherical covariance spectrum - anisotropic
    double spectrumSpherical(double kx, double ky, double kz) const;
    
    /// @brief Allocate FFTW buffers
    void allocateBuffers();
    
    /// @brief Free FFTW buffers
    void freeBuffers();
    
    // Grid parameters
    int m_N;                    ///< Grid size (N x N x N)
    double m_dx, m_dy, m_dz;    ///< Grid spacing
    double m_correlationLengthX; ///< Correlation length in X direction
    double m_correlationLengthY; ///< Correlation length in Y direction
    double m_correlationLengthZ; ///< Correlation length in Z direction
    double m_variance;          ///< Target variance
    
    // Correlation model
    CorrelationModel m_model = CorrelationModel::Gaussian;
    
    // FFTW buffers (MKL implementation)
    fftw_complex* m_frequencyBuffer = nullptr;
    double* m_spatialBuffer = nullptr;
    fftw_plan m_plan = nullptr;
    
    // Random number generator
    std::mt19937 m_generator;
};
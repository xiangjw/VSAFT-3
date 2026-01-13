/*m	Grid size(e.g., $N = 2 ^ 6 = 64$).
itp	Switch / Case inside get_spectrum(). (1 = Exponential, 2 = Gaussian, etc.)
nseed	Pass to std::mt19937 constructor.
sigsq	Used as a multiplier in the Spectral Density function.
scale	Used to define the width of the filter in the frequency domain.
*/

#include <iostream>
#include <vector>
#include <complex>
#include <cmath>
#include <fftw3.h> // The standard C++ FFT library
#include <random>

class RFG_3D {
public:
    int N;             // Must be 2^n for Gutjahr-style efficiency
    double dx, dy, dz; // Grid spacing
    double scale;      // Correlation length
    double sigsq;      // Target variance

    RFG_3D(int n_size, double s, double var) : N(n_size), scale(s), sigsq(var) {}

    // Example Spectral Density Function (Gaussian Covariance Model)
    double get_spectrum(double k_mag) {
        // This is the 3D Fourier Transform of the Gaussian Covariance
        // S(k) = (sigsq * scale^3 / (8 * pi^1.5)) * exp(-(k^2 * scale^2) / 4)
        return (sigsq * std::pow(scale, 3) / (8.0 * std::pow(M_PI, 1.5))) * std::exp(-std::pow(k_mag * scale, 2) / 4.0);
    }

    void generate() {
        size_t total_size = N * N * N;
        fftw_complex* out = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * total_size);
        double* in = (double*)fftw_malloc(sizeof(double) * total_size);

        std::mt19937 gen(std::random_device{}());
        std::normal_distribution<double> dist(0.0, 1.0);

        // 1. Generate Frequency Domain (White Noise * sqrt(Spectrum))
        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < N; ++j) {
                for (int k = 0; k < N; ++k) {
                    double kx = (i > N / 2) ? (i - N) : i;
                    double ky = (j > N / 2) ? (j - N) : j;
                    double kz = (k > N / 2) ? (k - N) : k;
                    double k_mag = 2.0 * M_PI * std::sqrt(kx * kx + ky * ky + kz * kz) / (N * 1.0); // Simplified dx=1

                    double S = std::sqrt(get_spectrum(k_mag));
                    int idx = (i * N + j) * N + k;

                    out[idx][0] = dist(gen) * S; // Real part
                    out[idx][1] = dist(gen) * S; // Imaginary part
                }
            }
        }

        // 2. Transform to Spatial Domain
        fftw_plan p = fftw_plan_dft_c2r_3d(N, N, N, out, in, FFTW_ESTIMATE);
        fftw_execute(p);

        // 3. Post-process (Normalization)
        // Note: FFTW does not scale by 1/N. You must do this manually.
        for (size_t i = 0; i < total_size; ++i) in[i] /= total_size;

        // Clean up
        fftw_destroy_plan(p);
        fftw_free(out);
        fftw_free(in);
    }
};



include "Random3D.h"
#include <iostream>
#include <QProgressDialog>
#include <QApplication>

// Example 1: Generate a basic random field
void generateBasicField() {
    try {
        // Create generator: 64x64x64 grid, 1m spacing, 10m correlation length, variance=1.0
        Random3D generator(64, 1.0, 1.0, 1.0, 10.0, 1.0);
        
        // Generate field with random seed
        std::vector<double> field = generator.generate();
        
        // Use the field data...
        std::cout << "Generated " << field.size() << " values" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}

// Example 2: Generate field with progress dialog
void generateFieldWithProgress(QWidget* parent) {
    try {
        const int gridSize = 128;
        Random3D generator(gridSize, 0.5, 0.5, 0.5, 5.0, 2.0);
        
        QProgressDialog progress("Generating random field...", "Cancel", 0, 100, parent);
        progress.setWindowModality(Qt::WindowModal);
        progress.setValue(10);
        QApplication::processEvents();
        
        // Set correlation model
        generator.setCorrelationModel(Random3D::CorrelationModel::Gaussian);
        
        progress.setValue(30);
        QApplication::processEvents();
        
        // Generate field
        std::vector<double> field = generator.generate(12345); // Fixed seed for reproducibility
        
        progress.setValue(90);
        QApplication::processEvents();
        
        // Process field data...
        // Calculate statistics
        double mean = 0.0;
        for (double val : field) {
            mean += val;
        }
        mean /= field.size();
        
        double variance = 0.0;
        for (double val : field) {
            variance += (val - mean) * (val - mean);
        }
        variance /= field.size();
        
        std::cout << "Mean: " << mean << ", Variance: " << variance << std::endl;
        
        progress.setValue(100);
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}

// Example 3: Compare different correlation models
void compareCorrelationModels() {
    try {
        Random3D generator(64, 1.0, 1.0, 1.0, 8.0, 1.0);
        
        // Gaussian model
        generator.setCorrelationModel(Random3D::CorrelationModel::Gaussian);
        auto field_gaussian = generator.generate(42);
        
        // Exponential model
        generator.setCorrelationModel(Random3D::CorrelationModel::Exponential);
        auto field_exponential = generator.generate(42);
        
        // Spherical model
        generator.setCorrelationModel(Random3D::CorrelationModel::Spherical);
        auto field_spherical = generator.generate(42);
        
        std::cout << "Generated fields with different correlation models" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}
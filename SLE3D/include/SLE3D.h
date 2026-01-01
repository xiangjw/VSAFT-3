#pragma once

#ifdef _WIN32
    #ifdef SLE3D_EXPORTS
        #define SLE3D_API __declspec(dllexport)
    #else
        #define SLE3D_API __declspec(dllimport)
    #endif
#else
    #define SLE3D_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Declare Fortran routines with C linkage
// Adjust these based on your actual Fortran subroutines

SLE3D_API void sle3d_init(int* nx, int* ny, int* nz);
SLE3D_API void sle3d_solve(double* matrix, double* rhs, double* solution, int* n);
SLE3D_API void sle3d_cleanup();

// Add more function declarations as needed

#ifdef __cplusplus
}
#endif
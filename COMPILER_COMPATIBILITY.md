# Compiler Compatibility Issue with VTK

## Problem

When building this project with the Intel C++ Compiler (icx), you may encounter errors like:

```
static_cast from 'vtkObjectBase *' to 'vtkUnstructuredGrid *', which are not related by inheritance, is not allowed
```

## Root Cause

The VTK libraries installed at `F:/Libs/VTK/Install` were compiled with **Microsoft Visual C++ (MSVC)**. The Intel C++ Compiler (icx/icpx), which is based on Clang/LLVM, has **ABI (Application Binary Interface) incompatibilities** with MSVC-compiled libraries.

This is not a bug in the code or the VTK headers - it's a fundamental mismatch between:
- The compiler used to build VTK (MSVC)
- The compiler trying to use VTK (Intel icx)

## Solutions

### Solution 1: Use MSVC Compiler (Recommended)

Switch to using the MSVC compiler which matches how VTK was built:

1. In Visual Studio, open CMake Settings or use the CMake Presets dropdown
2. Select the `win-msvc-debug` or `win-msvc-release` preset
3. Reconfigure and rebuild the project

### Solution 2: Rebuild VTK with Intel Compiler

If you must use the Intel C++ compiler:

1. Download VTK 9.5 source code
2. Build VTK from source using Intel icx compiler
3. Update `VTK_DIR` in `CMakePresets.json` to point to your Intel-built VTK installation

### Solution 3: Use Intel Compiler in MSVC-Compatible Mode

This is experimental and may not work fully:

The `CMakeLists.txt` has been updated with Intel-specific flags, but due to deep ABI differences, this is unlikely to resolve all issues.

## Current Configuration

The project now includes CMake presets for both compilers:

- **win-msvc-debug** / **win-msvc-release** - Use MSVC (recommended)
- **win-intel-debug** / **win-intel-release** - Use Intel icx (requires Intel-built VTK)

## Recommendation

**Use the MSVC compiler** (`win-msvc-debug` or `win-msvc-release` presets) to avoid these compatibility issues, since your VTK installation was built with MSVC.

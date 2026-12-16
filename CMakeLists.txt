cmake_minimum_required(VERSION 3.24)

# Read version from version.txt
file(STRINGS "${CMAKE_SOURCE_DIR}/version.txt" VERSION_FILE_CONTENTS)
foreach(LINE ${VERSION_FILE_CONTENTS})
    if(LINE MATCHES "^MAJOR_VERSION=([0-9]+)$")
        set(PROJECT_VERSION_MAJOR ${CMAKE_MATCH_1})
    elseif(LINE MATCHES "^MINOR_VERSION=([0-9]+)$")
        set(PROJECT_VERSION_MINOR ${CMAKE_MATCH_1})
    elseif(LINE MATCHES "^PATCH_VERSION=([0-9]+)$")
        set(PROJECT_VERSION_PATCH ${CMAKE_MATCH_1})
    endif()
endforeach()

if(NOT DEFINED PROJECT_VERSION_MAJOR OR NOT DEFINED PROJECT_VERSION_MINOR OR NOT DEFINED PROJECT_VERSION_PATCH)
    message(FATAL_ERROR "Failed to read version from version.txt")
endif()

set(PROJECT_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}")

# Define project with version
project(VSAFT3 
    VERSION ${PROJECT_VERSION}
    LANGUAGES CXX Fortran
)

message(STATUS "Building VSaft3 version ${PROJECT_VERSION}")

# Generate version header file
configure_file(
    "${CMAKE_SOURCE_DIR}/version.h.in"
    "${CMAKE_BINARY_DIR}/generated/version.h"
    @ONLY
)

# C++ Standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Force Release CRT (/MD) globally — required because VTK and other third-party
# static libs are Release-only builds. Prevents LNK2038 RuntimeLibrary mismatch.
# Note: this disables _ITERATOR_DEBUG_LEVEL=2 in Debug builds (acceptable trade-off).
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")

# Enable Fortran
enable_language(Fortran)

# Set output directories for all targets
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/binaries/$<CONFIG>)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/binaries/$<CONFIG>)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/binaries/$<CONFIG>)

# Qt MOC/UIC/RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Compiler options
if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/permissive->)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/W4>)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/EHsc>)
    add_compile_options(/MP)
endif()

# Definitions
add_compile_definitions($<$<COMPILE_LANGUAGE:CXX>:_USE_MATH_DEFINES>)
add_compile_definitions($<$<COMPILE_LANGUAGE:CXX>:NOMINMAX>)

# VTK 9.6 modules
set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG "Release")

# Find required packages
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Charts Network)

find_package(VTK 9.6 REQUIRED COMPONENTS
    CommonCore
    CommonDataModel
    FiltersCore
    FiltersGeometry
    FiltersModeling
    FiltersExtraction
    FiltersGeneral
    InteractionStyle
    InteractionWidgets
    RenderingCore
    RenderingOpenGL2
    RenderingUI
    GUISupportQt
)

# ========== Intel MKL Configuration (REQUIRED) ==========
message(STATUS "")
message(STATUS "========================================================")
message(STATUS "Configuring Intel MKL (FFTW3 interface)...")
message(STATUS "========================================================")

# Intel MKL configuration for FFTW3-compatible interface
set(MKL_INTERFACE "ilp64" CACHE STRING "MKL interface layer")
set(MKL_THREADING "intel_thread" CACHE STRING "MKL threading layer")
set(MKL_LINK "dynamic" CACHE STRING "MKL linking method")

find_package(MKL CONFIG REQUIRED)

if(MKL_FOUND)
    # Find MKL root directory
    if(DEFINED ENV{MKLROOT})
        set(MKL_ROOT $ENV{MKLROOT})
    elseif(DEFINED ENV{ONEAPI_ROOT})
        set(MKL_ROOT "$ENV{ONEAPI_ROOT}/mkl/latest")
    endif()
    
    # Verify FFTW wrapper headers exist
    if(MKL_ROOT)
        set(MKL_FFTW_INCLUDE "${MKL_ROOT}/include/fftw")
        if(EXISTS "${MKL_FFTW_INCLUDE}/fftw3.h")
            message(STATUS "✓ Intel MKL found: ${MKL_ROOT}")
            message(STATUS "  MKL version: ${MKL_VERSION}")
            message(STATUS "  FFTW3 wrapper: ${MKL_FFTW_INCLUDE}/fftw3.h")
            message(STATUS "  Interface: ${MKL_INTERFACE}")
            message(STATUS "  Threading: ${MKL_THREADING}")
            message(STATUS "  Link: ${MKL_LINK}")
        else()
            message(FATAL_ERROR "Intel MKL found but FFTW3 wrapper headers missing at: ${MKL_FFTW_INCLUDE}")
        endif()
    else()
        message(WARNING "MKL_ROOT not set. Please set MKLROOT or ONEAPI_ROOT environment variable.")
    endif()
   # Intel MKL 2025 stores all library paths as noconfig properties (IMPORTED_IMPLIB,
   # IMPORTED_LOCATION — no _RELEASE/_DEBUG suffix) and leaves IMPORTED_CONFIGURATIONS
   # empty. CMAKE_MAP_IMPORTED_CONFIG_DEBUG="Release" triggers CMP0111 to look for
   # IMPORTED_IMPLIB_RELEASE, which doesn't exist, causing generation to fail.
   # Fix: promote the noconfig values to explicit RELEASE config so the mapping resolves.
   foreach(_mkl_target IN ITEMS
       MKL::mkl_intel_ilp64
       MKL::mkl_${MKL_THREADING}
       MKL::mkl_core
       IOMP5::iomp5_dll
   )
       if(NOT TARGET ${_mkl_target})
           continue()
       endif()
       get_target_property(_type ${_mkl_target} TYPE)
       if(_type STREQUAL "INTERFACE_LIBRARY")
           continue()
       endif()
       set_property(TARGET ${_mkl_target} APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
       foreach(_prop IN ITEMS IMPORTED_LOCATION IMPORTED_IMPLIB)
           get_target_property(_val ${_mkl_target} ${_prop})
           if(_val AND NOT _val MATCHES "NOTFOUND")
               set_property(TARGET ${_mkl_target} PROPERTY "${_prop}_RELEASE" "${_val}")
           endif()
       endforeach()
   endforeach()
   unset(_mkl_target)
   unset(_type)
   unset(_prop)
   unset(_val)
else()
    message(FATAL_ERROR 
        "Intel MKL is REQUIRED but not found.\n"
        "Please install Intel oneAPI Math Kernel Library:\n"
        "  https://www.intel.com/content/www/us/en/developer/tools/oneapi/onemkl.html\n"
        "\n"
        "After installation, ensure environment variables are set:\n"
        "  MKLROOT or ONEAPI_ROOT\n"
        "\n"
        "You can initialize the environment with:\n"
        "  \"C:\\Program Files (x86)\\Intel\\oneAPI\\setvars.bat\"\n"
    )
endif()

message(STATUS "========================================================")
message(STATUS "")

# Build order
add_subdirectory(SLE3D)      # Build SLE3D first
add_subdirectory(SLE3DRun)   # Test executable for SLE3D

# Build order: Model → Module → GUI
# Model (Data Layer) - No dependencies
add_subdirectory(Model)

# Module (Business Logic Layer) - Depends on Model
add_subdirectory(Module)

# GUI (Presentation Layer) - Depends on Module and Model
add_subdirectory(GUI)

# Tests (ctest). BUILD_TESTING defaults to ON; set it OFF to skip.
include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
endif()

# One deployment step for executables sharing an output directory. Only use imported DLLs here:
# the project's DLLs are built directly into that directory by their own targets.
if(WIN32)
    set(RUNTIME_DLLS)
    foreach(module Core Gui Widgets Charts Network OpenGL OpenGLWidgets)
        list(APPEND RUNTIME_DLLS $<TARGET_FILE:Qt6::${module}>)
    endforeach()
    if(BUILD_TESTING)
        list(APPEND RUNTIME_DLLS $<TARGET_FILE:Qt6::Test>)
    endif()
    set(RUNTIME_PLUGINS $<TARGET_FILE:Qt6::QWindowsIntegrationPlugin>)
    if(TARGET Qt6::QOffscreenIntegrationPlugin)
        list(APPEND RUNTIME_PLUGINS $<TARGET_FILE:Qt6::QOffscreenIntegrationPlugin>)
    endif()
    # The window icon is app.ico, which Qt decodes through the qico image-format plugin.
    # Without the Qt target these commands are omitted, so the deploy step stays valid.
    set(RUNTIME_IMAGE_COMMANDS)
    if(TARGET Qt6::QICOPlugin)
        list(APPEND RUNTIME_IMAGE_COMMANDS
            COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/imageformats"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:Qt6::QICOPlugin> "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/imageformats")
    endif()

    if(CMAKE_Fortran_COMPILER_ID MATCHES "Intel")
        get_filename_component(INTEL_COMPILER_DIR "${CMAKE_Fortran_COMPILER}" DIRECTORY)
        list(APPEND RUNTIME_DLLS "${INTEL_COMPILER_DIR}/libmmd.dll"
            "${INTEL_COMPILER_DIR}/libifcoremd.dll" "${INTEL_COMPILER_DIR}/libifportMD.dll"
            "${INTEL_COMPILER_DIR}/libiomp5md.dll" "${INTEL_COMPILER_DIR}/svml_dispmd.dll")
        if(CMAKE_BUILD_TYPE MATCHES "Debug")
            list(APPEND RUNTIME_DLLS "${INTEL_COMPILER_DIR}/libmmdd.dll"
                "${INTEL_COMPILER_DIR}/libifcoremdd.dll")
        endif()
        # MKL loads CPU-specific DLLs at runtime.
        file(GLOB MKL_CPU_DLLS "${MKL_ROOT}/bin/mkl_avx*.dll" "${MKL_ROOT}/bin/mkl_def*.dll"
            "${MKL_ROOT}/bin/mkl_vml_*.dll")
        if(TARGET MKL::mkl_${MKL_THREADING})
            list(APPEND RUNTIME_DLLS $<TARGET_FILE:MKL::mkl_${MKL_THREADING}>)
        endif()
        list(APPEND RUNTIME_DLLS $<TARGET_FILE:MKL::mkl_core> ${MKL_CPU_DLLS})
    endif()
    get_filename_component(VTK_RUNTIME_DIR "${VTK_DIR}/../../../bin" ABSOLUTE)
    if(TARGET TBB::tbb)
        list(APPEND RUNTIME_DLLS $<TARGET_FILE:TBB::tbb>)
        set(TBB_RUNTIME_DIR $<TARGET_FILE_DIR:TBB::tbb>)
    endif()
    add_custom_target(runtime_deploy
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/platforms"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${RUNTIME_PLUGINS} "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/platforms"
        ${RUNTIME_IMAGE_COMMANDS}
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${RUNTIME_DLLS} "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
        COMMAND ${CMAKE_COMMAND}
            "-DVTK_RUNTIME_LIST=${CMAKE_BINARY_DIR}/vtk-runtime-$<CONFIG>.txt"
            "-DVTK_RUNTIME_DIR=${VTK_RUNTIME_DIR}"
            "-DQT_RUNTIME_DIR=$<TARGET_FILE_DIR:Qt6::Core>"
            "-DINTEL_RUNTIME_DIR=${INTEL_COMPILER_DIR}"
            "-DMKL_RUNTIME_DIR=${MKL_ROOT}/bin"
            "-DTBB_RUNTIME_DIR=${TBB_RUNTIME_DIR}"
            "-DRUNTIME_OUTPUT_DIR=${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
            -P "${CMAKE_SOURCE_DIR}/tools/deploy-vtk.cmake"
        COMMAND_EXPAND_LISTS
        VERBATIM)
    add_dependencies(VSaft3 runtime_deploy)
    add_dependencies(RUNSLE3D runtime_deploy)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

if(WIN32)
    set(runtime_targets VSaft3 RUNSLE3D)
    if(BUILD_TESTING)
        get_property(test_targets DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests" PROPERTY BUILDSYSTEM_TARGETS)
        foreach(target IN LISTS test_targets)
            get_target_property(target_type ${target} TYPE)
            if(target_type STREQUAL "EXECUTABLE")
                list(APPEND runtime_targets ${target})
            endif()
        endforeach()
    endif()
    set(runtime_library_list "")
    foreach(target IN LISTS runtime_targets)
        string(APPEND runtime_library_list "$<JOIN:$<TARGET_RUNTIME_DLLS:${target}>,\n>\n")
    endforeach()
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/vtk-runtime-$<CONFIG>.txt" CONTENT "${runtime_library_list}")
endif()

# Set startup project for Visual Studio
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} 
    PROPERTY VS_STARTUP_PROJECT GUI
)

if(MSVC)
   # Include WiX installer project
    include_external_msproject(
        InstallerProject 
        "${CMAKE_CURRENT_SOURCE_DIR}/Install/Install.wixproj"
        TYPE FAE04EC0-301F-11D3-BF4B-00C04F79EFBC  # WiX project type GUID
        GUID "04CD7903-02CC-2C60-B54A-F9F77A599D77"   # ProjectGuid of Install.wixproj in Install.sln
        PLATFORM ${CMAKE_VS_PLATFORM_NAME}
    )
    
    # Make installer depend on main executable
    add_dependencies(InstallerProject VSaft3)
    
    # Exclude from default build (build manually when needed)
    set_target_properties(InstallerProject PROPERTIES 
        EXCLUDE_FROM_DEFAULT_BUILD TRUE
        EXCLUDE_FROM_ALL TRUE
    )
endif()

# Installation rules (optional)
install(TARGETS VSaft3 Model Module SLE3D
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# Print configuration summary
message(STATUS "===== VSaft3 Configuration =====")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "  Major: ${PROJECT_VERSION_MAJOR}")
message(STATUS "  Minor: ${PROJECT_VERSION_MINOR}")
message(STATUS "  Patch: ${PROJECT_VERSION_PATCH}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Qt6 Version: ${Qt6_VERSION}")
message(STATUS "VTK Version: ${VTK_VERSION}")
message(STATUS "Intel MKL: ${MKL_VERSION} (FFTW3 interface)")
message(STATUS "===============================")

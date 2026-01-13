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

# Define project with version (add C for FFTW)
project(VSAFT3 
    VERSION ${PROJECT_VERSION}
    LANGUAGES C CXX Fortran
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

# Disable Vulkan support globally
set(INPUT_vulkan "no" CACHE STRING "Disable Qt Vulkan support" FORCE)
set(FEATURE_vulkan OFF CACHE BOOL "Disable Qt Vulkan feature" FORCE)
set(QT_FEATURE_vulkan OFF CACHE BOOL "Disable Qt Vulkan support" FORCE)
set(CMAKE_DISABLE_FIND_PACKAGE_Vulkan TRUE)
set(CMAKE_DISABLE_FIND_PACKAGE_WrapVulkanHeaders TRUE)

# Find required packages
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Charts)

# VTK 9.5 modules
set(VTK_USE_VULKAN OFF CACHE BOOL "Disable Vulkan rendering backend" FORCE)
find_package(VTK 9.5 REQUIRED COMPONENTS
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

# ===== FFTW Configuration (Build from Local Source) =====
option(USE_FFTW "Enable FFTW support (build from source)" ON)

if(USE_FFTW)
    message(STATUS "")
    message(STATUS "========================================================")
    message(STATUS "Configuring FFTW (build from source)...")
    message(STATUS "========================================================")
    
    # Check if FFTW source directory exists
    set(FFTW_SOURCE_DIR "${CMAKE_SOURCE_DIR}/fftw")
    
    if(EXISTS "${FFTW_SOURCE_DIR}/CMakeLists.txt")
        message(STATUS "Found FFTW source at: ${FFTW_SOURCE_DIR}")
        
        # Force FFTW to use Intel Math Library to match VTK
        if(CMAKE_C_COMPILER_ID STREQUAL "Intel" OR CMAKE_C_COMPILER_ID STREQUAL "IntelLLVM")
            message(STATUS "  Forcing FFTW to use Intel Math Library (libmmdd.lib) to match VTK")
        endif()
        
        # Configure FFTW build options BEFORE add_subdirectory
        set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)
        set(ENABLE_FLOAT OFF CACHE BOOL "Enable single precision" FORCE)
        set(ENABLE_LONG_DOUBLE OFF CACHE BOOL "Enable long double precision" FORCE)
        set(ENABLE_QUAD_PRECISION OFF CACHE BOOL "Enable quad precision" FORCE)
        set(ENABLE_SSE2 ON CACHE BOOL "Enable SSE2 optimizations" FORCE)
        set(ENABLE_AVX ON CACHE BOOL "Enable AVX optimizations" FORCE)
        set(ENABLE_AVX2 ON CACHE BOOL "Enable AVX2 optimizations" FORCE)
        set(BUILD_TESTS OFF CACHE BOOL "Build FFTW tests" FORCE)
        set(DISABLE_FORTRAN ON CACHE BOOL "Disable Fortran wrapper" FORCE)
        
        # Aggressively disable all threading support
        set(ENABLE_OPENMP OFF CACHE BOOL "Disable OpenMP" FORCE)
        set(ENABLE_THREADS OFF CACHE BOOL "Disable pthreads" FORCE)
        set(WITH_COMBINED_THREADS OFF CACHE BOOL "Disable combined threads" FORCE)
        
        # Enable IDE folder organization
        set_property(GLOBAL PROPERTY USE_FOLDERS ON)
        
        # Build FFTW as part of our project
        add_subdirectory(fftw)
        
        # FFTW creates targets - organize and configure them
        if(TARGET fftw3)
            # Create alias for consistent naming
            if(NOT TARGET FFTW3::fftw3)
                add_library(FFTW3::fftw3 ALIAS fftw3)
            endif()
            
            # Ensure FFTW_NO_DLL is set for static linking
            target_compile_definitions(fftw3 PUBLIC FFTW_NO_DLL)
            
            # Force FFTW to exclude libm.lib and use libmmdd.lib instead (to match VTK)
            if(CMAKE_C_COMPILER_ID STREQUAL "Intel" OR CMAKE_C_COMPILER_ID STREQUAL "IntelLLVM")
                # Use INTERFACE to propagate to consumers without affecting FFTW itself
                target_link_options(fftw3 INTERFACE /NODEFAULTLIB:libm.lib)
            endif()
            
            set(FFTW_FOUND TRUE)
            
            message(STATUS "")
            message(STATUS "✓✓✓ FFTW Configured Successfully ✓✓✓")
            message(STATUS "  Source: ${FFTW_SOURCE_DIR}")
            message(STATUS "  Type: Static library, double precision only")
            message(STATUS "  Optimizations: SSE2, AVX, AVX2")
            message(STATUS "  CMake Target: fftw3 (alias: FFTW3::fftw3)")
            message(STATUS "  Threads: Disabled")
            message(STATUS "  Math Library: Intel Math Library (libmmdd.lib) - matches VTK")
        else()
            message(FATAL_ERROR "FFTW build failed - target 'fftw3' not created")
        endif()
        
        # Handle fftw3_threads if it exists - hide it in a collapsed folder
        if(TARGET fftw3_threads)
            set_target_properties(fftw3_threads PROPERTIES
                FOLDER "CMakePredefinedTargets/FFTW_Unused"
                EXCLUDE_FROM_ALL TRUE
                EXCLUDE_FROM_DEFAULT_BUILD TRUE
            )
            message(STATUS "  Note: fftw3_threads target hidden (not used)")
        endif()
    else()
        message(WARNING "========================================")
        message(WARNING "FFTW source not found!")
        message(WARNING "")
        message(WARNING "Expected location: ${FFTW_SOURCE_DIR}")
        message(WARNING "")
        message(WARNING "Please ensure FFTW source is extracted to:")
        message(WARNING "  ${CMAKE_SOURCE_DIR}/fftw/")
        message(WARNING "")
        message(WARNING "The directory should contain:")
        message(WARNING "  - CMakeLists.txt")
        message(WARNING "  - api/")
        message(WARNING "  - kernel/")
        message(WARNING "  - dft/")
        message(WARNING "  - etc...")
        message(WARNING "")
        message(WARNING "FFTW support will be disabled.")
        message(WARNING "========================================")
        set(FFTW_FOUND FALSE)
        set(USE_FFTW OFF)
    endif()
    
    message(STATUS "========================================================")
    message(STATUS "")
endif()

# ===== End FFTW Configuration =====

add_subdirectory(SLE3D)      # Build SLE3D first
add_subdirectory(SLE3DRun)   # Test executable for SLE3D

# Build order: Model → Module → GUI
# Model (Data Layer) - No dependencies
add_subdirectory(Model)

# Module (Business Logic Layer) - Depends on Model
add_subdirectory(Module)

# GUI (Presentation Layer) - Depends on Module and Model
add_subdirectory(GUI)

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
        GUID "YOUR-INSTALLER-GUID-HERE"             # Optional: specific GUID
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
install(TARGETS VSaft3 Model Module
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
message(STATUS "FFTW Support: ${USE_FFTW}")
if(FFTW_FOUND)
    message(STATUS "  FFTW: Built from source (double precision, static)")
endif()
message(STATUS "===============================")
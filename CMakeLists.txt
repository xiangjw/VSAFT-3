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

# Validate that version was read successfully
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
message(STATUS "===============================")
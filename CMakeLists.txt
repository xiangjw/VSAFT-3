cmake_minimum_required(VERSION 3.24)
project(VSaft3 LANGUAGES CXX)

# Project version
set(PROJECT_VERSION_MAJOR 1)
set(PROJECT_VERSION_MINOR 0)
set(PROJECT_VERSION_PATCH 0)
set(PROJECT_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}")

# C++ Standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt MOC/UIC/RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Compiler options
if(MSVC)
    add_compile_options(/permissive- /W4 /EHsc)
endif()
add_definitions(-D_USE_MATH_DEFINES -DNOMINMAX)

# Disable Vulkan support globally
set(INPUT_vulkan "no" CACHE STRING "Disable Qt Vulkan support" FORCE)
set(FEATURE_vulkan OFF CACHE BOOL "Disable Qt Vulkan feature" FORCE)
set(QT_FEATURE_vulkan OFF CACHE BOOL "Disable Qt Vulkan support" FORCE)
set(CMAKE_DISABLE_FIND_PACKAGE_Vulkan TRUE)
set(CMAKE_DISABLE_FIND_PACKAGE_WrapVulkanHeaders TRUE)

# Find required packages
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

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

# Build order: Model → Module → GUI
# Model (Data Layer) - No dependencies
add_subdirectory(Model)

# Module (Business Logic Layer) - Depends on Model
add_subdirectory(Module)

# GUI (Presentation Layer) - Depends on Module and Model
add_subdirectory(GUI)

# Installation rules (optional)
install(TARGETS VSaft3 Model Module
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# Print configuration summary
message(STATUS "===== VSaft3 Configuration =====")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Qt6 Version: ${Qt6_VERSION}")
message(STATUS "VTK Version: ${VTK_VERSION}")
message(STATUS "===============================")
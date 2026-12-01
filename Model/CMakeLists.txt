cmake_minimum_required(VERSION 3.24)

project(Model LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Model library sources
set(MODEL_SOURCES
    src/GridData.cpp
    src/SimulationMesh.cpp
    src/MaterialData.cpp
    src/BoundaryConditionData.cpp
    src/GridBuilder.cpp
    src/TimeStepData.cpp
    src/ModelSettings.cpp
    src/MaterialDefinition.cpp
    src/State.cpp
    src/InitialConditionData.cpp
    src/WellDefinition.cpp
    src/WellData.cpp
    src/Stress.cpp
    src/StressData.cpp
    src/HardData.cpp
    src/HydroProperties.cpp
    src/PropertyAssignment.cpp
    src/WellStressAssignment.cpp
    src/Random3D.cpp
)

# Model library headers
set(MODEL_HEADERS
    include/ModelExport.h
    include/GridData.h
    include/SimulationMesh.h
    include/BaseCellMap.h
    include/GridBuilder.h
    include/AxisCoordinates.h
    include/MaterialDefinition.h
    include/MaterialData.h
    include/BoundaryConditionData.h
    include/TimeStepData.h
    include/ModelSettings.h
    include/State.h
    include/InitialConditionData.h
    include/WellDefinition.h
    include/WellData.h
    include/Stress.h
    include/StressData.h
    include/HardData.h
    include/HydroProperties.h
    include/PropertyAssignment.h
    include/WellStressAssignment.h
    include/Random3D.h
)

# Create shared library
add_library(Model SHARED
    ${MODEL_SOURCES}
    ${MODEL_HEADERS}
)

# Define MODEL_LIBRARY when building the Model library
target_compile_definitions(Model PRIVATE MODEL_LIBRARY)

# Include directories
target_include_directories(Model
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link dependencies (Qt6 Gui for QColor, VTK for grid operations)
target_link_libraries(Model
    PUBLIC
        Qt6::Core
        Qt6::Gui          # Provides QColor
        VTK::CommonCore
        VTK::CommonDataModel
)

# ========== Intel MKL FFTW3 Support (REQUIRED) ==========
find_package(MKL CONFIG REQUIRED)

# MKL FFTW interface headers are in a subdirectory
if(MKL_FOUND)
    # Get MKL root directory
    get_target_property(MKL_INCLUDE_DIRS MKL::MKL INTERFACE_INCLUDE_DIRECTORIES)
    
    # Add both main include dir and fftw subdirectory
    target_include_directories(Model PRIVATE 
        ${MKL_INCLUDE_DIRS}
        ${MKL_ROOT}/include/fftw
    )
    
    # Link MKL libraries
    target_link_libraries(Model PRIVATE MKL::MKL)
    
    # ✅ Define USE_FFTW to enable FFT-based random field generation
    target_compile_definitions(Model PRIVATE USE_FFTW)
    
    message(STATUS "MKL include directories: ${MKL_INCLUDE_DIRS}")
    message(STATUS "MKL root: ${MKL_ROOT}")
    message(STATUS "USE_FFTW enabled for random field generation")
endif()

# Set library properties
set_target_properties(Model PROPERTIES
    OUTPUT_NAME "Model"
    DEBUG_POSTFIX ""
)

# Alias for consistent naming
add_library(VSaft3::Model ALIAS Model)

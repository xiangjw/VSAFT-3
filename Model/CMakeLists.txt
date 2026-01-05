cmake_minimum_required(VERSION 3.24)

project(Model LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Model library sources
set(MODEL_SOURCES
    src/GridData.cpp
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
    src/StressData.cpp               # NEW: Stress assignment management
    src/HardData.cpp
    src/HydroProperties.cpp
    src/WellStressAssignment.cpp
)

# Model library headers
set(MODEL_HEADERS
    include/ModelExport.h
    include/GridData.h
    include/GridBuilder.h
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
    include/StressData.h              # NEW: Stress assignment management
    include/HardData.h
    include/HydroProperties.h
    include/WellStressAssignment.h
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

# Set library properties
set_target_properties(Model PROPERTIES
    OUTPUT_NAME "Model"
    DEBUG_POSTFIX ""
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}
    RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

# Windows-specific: Copy DLL to build directory
if(WIN32)
    add_custom_command(TARGET Model POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Model>
            ${CMAKE_BINARY_DIR}
        COMMENT "Copying Model.dll to output directory"
    )
endif()

# Alias for consistent naming
add_library(VSaft3::Model ALIAS Model)
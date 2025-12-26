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
)

# Model library headers
set(MODEL_HEADERS
    include/ModelExport.h
    include/GridData.h
    include/GridBuilder.h
    include/MaterialDefinition.h    # Add this line
    include/MaterialData.h
    include/BoundaryConditionData.h
    include/TimeStepData.h
)

# Create shared library
add_library(Model SHARED
    ${MODEL_SOURCES}
    ${MODEL_HEADERS}
)

# Define export macro
target_compile_definitions(Model PRIVATE MODEL_EXPORTS)

# Include directories
target_include_directories(Model
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/Model>
)

# Link dependencies (Qt6 Gui for QColor, VTK for grid operations)
target_link_libraries(Model
    PUBLIC
        Qt6::Core
        Qt6::Gui
        VTK::CommonCore
        VTK::CommonDataModel
)

# Windows DLL settings
if(WIN32)
    set_target_properties(Model PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        OUTPUT_NAME "Model"
        DEBUG_POSTFIX "d"
    )
endif()

# Alias for consistent naming
add_library(VSaft3::Model ALIAS Model)
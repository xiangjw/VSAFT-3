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
)

# Model library headers
set(MODEL_HEADERS
    include/GridData.h
    include/MaterialData.h
    include/BoundaryConditionData.h
    include/GridBuilder.h
    include/ModelExport.h
    include/DataLayerExport.h
)

# Create shared library
add_library(Model SHARED
    ${MODEL_SOURCES}
    ${MODEL_HEADERS}
)

# Define export macro - CHANGED FROM MODEL_EXPORTS TO DATALAYER_EXPORTS
target_compile_definitions(Model PRIVATE DATALAYER_EXPORTS)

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
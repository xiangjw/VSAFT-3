cmake_minimum_required(VERSION 3.24)

project(DataLayer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# DataLayer sources
set(DATALAYER_SOURCES
    GridData.cpp
    MaterialData.cpp
    BoundaryConditionData.cpp
    GridBuilder.cpp
)

# DataLayer headers
set(DATALAYER_HEADERS
    ../../include/DataLayer/GridData.h
    ../../include/DataLayer/MaterialData.h
    ../../include/DataLayer/BoundaryConditionData.h
    ../../include/DataLayer/GridBuilder.h
    ../../include/DataLayer/DataLayerExport.h
)

# Create shared library
add_library(DataLayer SHARED
    ${DATALAYER_SOURCES}
    ${DATALAYER_HEADERS}
)

# Define export macro
target_compile_definitions(DataLayer PRIVATE DATALAYER_EXPORTS)

# Include directories
target_include_directories(DataLayer
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# Link dependencies
target_link_libraries(DataLayer
    PUBLIC
        Qt6::Core
        Qt6::Gui
        VTK::CommonCore
        VTK::CommonDataModel
)

# Windows DLL export settings
if(WIN32)
    set_target_properties(DataLayer PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    )
endif()

# Set output name
set_target_properties(DataLayer PROPERTIES
    OUTPUT_NAME "DataLayer"
    DEBUG_POSTFIX "d"
)
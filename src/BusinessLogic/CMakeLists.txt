cmake_minimum_required(VERSION 3.24)

project(BusinessLogic LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# BusinessLogic sources
set(BUSINESSLOGIC_SOURCES
    ProjectManager.cpp
)

# BusinessLogic headers
set(BUSINESSLOGIC_HEADERS
    ../../include/BusinessLogic/ProjectManager.h
    ../../include/BusinessLogic/BusinessLogicExport.h
)

# Create shared library
add_library(BusinessLogic SHARED
    ${BUSINESSLOGIC_SOURCES}
    ${BUSINESSLOGIC_HEADERS}
)

# Define export macro
target_compile_definitions(BusinessLogic PRIVATE BUSINESSLOGIC_EXPORTS)

# Include directories
target_include_directories(BusinessLogic
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# Link dependencies
target_link_libraries(BusinessLogic
    PUBLIC
        DataLayer
        Qt6::Core
)

# Windows DLL export settings
if(WIN32)
    set_target_properties(BusinessLogic PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    )
endif()

# Set output name
set_target_properties(BusinessLogic PROPERTIES
    OUTPUT_NAME "BusinessLogic"
    DEBUG_POSTFIX "d"
)
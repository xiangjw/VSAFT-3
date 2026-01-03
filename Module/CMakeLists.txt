cmake_minimum_required(VERSION 3.24)

project(Module LANGUAGES CXX)

# Module library sources
set(MODULE_SOURCES
    src/ProjectManager.cpp
    src/GridManager.cpp
)

# Module library headers
set(MODULE_HEADERS
    include/ProjectManager.h
    include/ModuleExport.h
)

# Create shared library
add_library(Module SHARED
    ${MODULE_SOURCES}
    ${MODULE_HEADERS}
)

# Define export macro
target_compile_definitions(Module PRIVATE MODULE_EXPORTS)

# Include directories
target_include_directories(Module
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include/Module>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Link dependencies (Model layer + Qt6 Core for signals/slots)
target_link_libraries(Module
    PUBLIC
        Model
        Qt6::Core
)

# Windows DLL settings
if(WIN32)
    set_target_properties(Module PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        OUTPUT_NAME "Module"
        DEBUG_POSTFIX "d"
    )
endif()

# Alias for consistent naming
add_library(VSaft3::Module ALIAS Module)
cmake_minimum_required(VERSION 3.16)

project(SLE3D VERSION 1.0.0 LANGUAGES Fortran)

# Build as shared library
set(BUILD_SHARED_LIBS ON)

# Fortran compiler flags
# Intel oneAPI 2025.x: ifort (ID="Intel") removed; ifx uses ID="IntelLLVM"
if(CMAKE_Fortran_COMPILER_ID MATCHES "Intel|IntelLLVM")
    set(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} /names:lowercase /integer-size:64 /real-size:64")
    set(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} /auto /heap-arrays /Qinit:zero /Qinit:snan /Qinit:arrays /fltconsistency")
    
    if(CMAKE_BUILD_TYPE MATCHES "Debug")
        set(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} /debug:full /dbglibs")
    endif()
elseif(CMAKE_Fortran_COMPILER_ID MATCHES "GNU")
    set(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} -ffree-form -fPIC")
    set(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} -fdefault-integer-8 -fdefault-real-8")
endif()

# Collect Fortran sources
file(GLOB SLE3D_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.f90"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.f"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.F90"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.F"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.for"
)

# Create shared library
add_library(SLE3D SHARED ${SLE3D_SOURCES})

# Set properties
# Output directories intentionally omitted — inherited from root CMAKE_*_OUTPUT_DIRECTORY
set_target_properties(SLE3D PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    Fortran_MODULE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/modules"
    OUTPUT_NAME "SLE3D"
)

# Include directories
target_include_directories(SLE3D
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/modules>
        $<INSTALL_INTERFACE:include>
)

# Export for Windows DLL
if(WIN32)
    target_compile_definitions(SLE3D PRIVATE SLE3D_EXPORTS)
endif()

# ✅ Create alias target (THIS IS CRITICAL)
add_library(SLE3D::SLE3D ALIAS SLE3D)
cmake_minimum_required(VERSION 3.16)

project(SLE3DRun LANGUAGES Fortran)

# Turn off Qt auto-generation for this Fortran-only project
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTORCC OFF)
set(CMAKE_AUTOUIC OFF)

# Fortran source files
set(SOURCES
    slerun.f90
)

# Fortran compiler flags for Intel Fortran
if(CMAKE_Fortran_COMPILER_ID MATCHES "Intel")
    # Intel Fortran compiler flags
    add_compile_options(
        /names:lowercase      # Lowercase external names
        /integer-size:64     # 64-bit integers
        /real-size:64        # 64-bit reals
        /auto                # Automatic arrays on stack
        /Qinit:zero          # Initialize to zero
        /Qinit:snan          # Initialize to signaling NaN
        /Qinit:arrays        # Initialize arrays
        /fltconsistency      # Floating point consistency
    )
    
    # Debug-specific flags
    if(CMAKE_BUILD_TYPE MATCHES "Debug")
        add_compile_options(
            /debug:full
            /dbglibs
        )
    endif()
elseif(CMAKE_Fortran_COMPILER_ID MATCHES "GNU")
    # GFortran flags (alternative)
    add_compile_options(
        -ffree-form
        -fPIC
        -fdefault-integer-8
        -fdefault-real-8
    )
endif()

# Create executable
add_executable(RUNSLE3D ${SOURCES})

# ✅ FIX: Link to SLE3D library (use base name, not alias)
target_link_libraries(RUNSLE3D PRIVATE SLE3D)

# Include directories
target_include_directories(RUNSLE3D PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/SLE3D/include
    ${CMAKE_BINARY_DIR}/SLE3D/modules  # Fortran module files
)

# Set output properties
set_target_properties(RUNSLE3D PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    OUTPUT_NAME "RUNSLE3D"
)

# Ensure SLE3D is built before RUNSLE3D
add_dependencies(RUNSLE3D SLE3D)

# Windows: Copy Intel Fortran runtime DLLs
if(WIN32 AND CMAKE_Fortran_COMPILER_ID MATCHES "Intel")
    # Check if using oneAPI
    if(DEFINED ENV{ONEAPI_ROOT})
        set(INTEL_COMPILER_DIR "$ENV{ONEAPI_ROOT}/compiler/latest/bin")
        
        if(CMAKE_BUILD_TYPE MATCHES "Debug")
            # Debug runtime DLLs
            add_custom_command(
                TARGET RUNSLE3D POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${INTEL_COMPILER_DIR}/libmmdd.dll"
                    "${INTEL_COMPILER_DIR}/libmmd.dll"
                    "${INTEL_COMPILER_DIR}/libifcoremdd.dll"
                    ${CMAKE_BINARY_DIR}
                COMMENT "Copying Intel Fortran Debug runtime DLLs"
                VERBATIM
            )
        else()
            # Release runtime DLLs
            add_custom_command(
                TARGET RUNSLE3D POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${INTEL_COMPILER_DIR}/libmmd.dll"
                    "${INTEL_COMPILER_DIR}/libifcoremd.dll"
                    ${CMAKE_BINARY_DIR}
                COMMENT "Copying Intel Fortran Release runtime DLLs"
                VERBATIM
            )
        endif()
    else()
        message(WARNING "ONEAPI_ROOT environment variable not set. Intel Fortran runtime DLLs will not be copied automatically.")
    endif()
endif()

# Optional: Copy SLE3D.dll to output directory
if(WIN32)
    add_custom_command(
        TARGET RUNSLE3D POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SLE3D>
            ${CMAKE_BINARY_DIR}
        COMMENT "Copying SLE3D.dll to output directory"
    )
endif()



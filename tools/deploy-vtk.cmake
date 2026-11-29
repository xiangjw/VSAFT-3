if(POLICY CMP0207)
    cmake_policy(SET CMP0207 NEW)
endif()
file(STRINGS "${VTK_RUNTIME_LIST}" runtime_libraries)
file(TO_CMAKE_PATH "${VTK_RUNTIME_DIR}" vtk_dir)
string(TOLOWER "${vtk_dir}/" vtk_prefix)
set(vtk_roots)
foreach(library IN LISTS runtime_libraries)
    file(TO_CMAKE_PATH "${library}" library_path)
    string(TOLOWER "${library_path}" normalized_path)
    string(FIND "${normalized_path}" "${vtk_prefix}" prefix_position)
    if(prefix_position EQUAL 0 AND EXISTS "${library_path}")
        list(APPEND vtk_roots "${library_path}")
    endif()
endforeach()
list(REMOVE_DUPLICATES vtk_roots)
if(NOT vtk_roots)
    message(FATAL_ERROR "No VTK runtime libraries found in ${VTK_RUNTIME_LIST}")
endif()

file(GET_RUNTIME_DEPENDENCIES
    LIBRARIES ${vtk_roots}
    DIRECTORIES "${vtk_dir}" "${QT_RUNTIME_DIR}" "${INTEL_RUNTIME_DIR}" "${MKL_RUNTIME_DIR}" "${TBB_RUNTIME_DIR}"
    RESOLVED_DEPENDENCIES_VAR dependencies
    UNRESOLVED_DEPENDENCIES_VAR missing
    PRE_EXCLUDE_REGEXES "api-ms-.*" "ext-ms-.*"
    POST_EXCLUDE_REGEXES "[/\\\\][Ww]indows[/\\\\][Ss]ystem32[/\\\\]")
if(missing)
    message(FATAL_ERROR "Unresolved VTK runtime dependencies: ${missing}")
endif()
foreach(library IN LISTS vtk_roots dependencies)
    file(TO_CMAKE_PATH "${library}" library_path)
    string(TOLOWER "${library_path}" normalized_path)
    string(FIND "${normalized_path}" "${vtk_prefix}" prefix_position)
    if(prefix_position EQUAL 0)
        get_filename_component(filename "${library_path}" NAME)
        file(COPY_FILE "${library_path}" "${RUNTIME_OUTPUT_DIR}/${filename}" ONLY_IF_DIFFERENT)
    endif()
endforeach()

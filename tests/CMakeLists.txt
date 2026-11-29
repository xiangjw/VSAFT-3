cmake_minimum_required(VERSION 3.24)

# Qt Test targets, registered with ctest. Run: ctest --test-dir build/<preset> -C Release
find_package(Qt6 REQUIRED COMPONENTS Core Test)

add_executable(tst_vsp_roundtrip tst_vsp_roundtrip.cpp)
target_compile_definitions(tst_vsp_roundtrip PRIVATE
    VSAFT_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
target_link_libraries(tst_vsp_roundtrip PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME vsp_roundtrip COMMAND tst_vsp_roundtrip)

# Project edits (undo/redo) through ProjectManager: Module only, no GUI.
add_executable(tst_project_edits tst_project_edits.cpp)
target_link_libraries(tst_project_edits PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME project_edits COMMAND tst_project_edits)

# The dialog sources are compiled in directly: they live in the VSaft3 executable.
add_executable(tst_simulation_runner tst_simulation_runner.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SimulationRunner.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SolverRunner.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/SimulationRunner.h)
target_include_directories(tst_simulation_runner PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_simulation_runner PRIVATE Qt6::Widgets Qt6::Test)
add_test(NAME simulation_runner COMMAND tst_simulation_runner)

add_executable(tst_grid_coloring tst_grid_coloring.cpp ${PROJECT_SOURCE_DIR}/GUI/src/GridColoring.cpp)
target_include_directories(tst_grid_coloring PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_grid_coloring PRIVATE Qt6::Test Model VTK::RenderingAnnotation VTK::RenderingCore VTK::FiltersCore VTK::FiltersGeometry)
add_test(NAME grid_coloring COMMAND tst_grid_coloring)

# GridLayers has no VTK dependency (Types.h only needs QColor).
add_executable(tst_grid_layers tst_grid_layers.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridLayers.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/GridLayers.h)
target_include_directories(tst_grid_layers PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_grid_layers PRIVATE Qt6::Gui Qt6::Test)
add_test(NAME grid_layers COMMAND tst_grid_layers)

# WellClassifier has no VTK code; Model supplies the Stress it reads.
add_executable(tst_well_classifier tst_well_classifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellClassifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/WellClassifier.h)
target_include_directories(tst_well_classifier PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_well_classifier PRIVATE Qt6::Core Qt6::Test Model)
add_test(NAME well_classifier COMMAND tst_well_classifier)

add_executable(tst_selection_controller tst_selection_controller.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SelectionController.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/SelectionController.h)
target_include_directories(tst_selection_controller PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_selection_controller PRIVATE Qt6::Gui Qt6::Test)
add_test(NAME selection_controller COMMAND tst_selection_controller)

# The legend panels are widgets only; ThemeLoader supplies their styling helpers.
add_executable(tst_material_legend tst_material_legend.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/MaterialLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/BaseLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/LegendItemWidget.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/MaterialLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/BaseLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/LegendItemWidget.h
    ${PROJECT_SOURCE_DIR}/GUI/include/ThemeLoader.h)
target_include_directories(tst_material_legend PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_material_legend PRIVATE Qt6::Widgets Qt6::Test Model)
# A Qt install without the offscreen plugin runs the test on the default platform instead.
if(TARGET Qt6::QOffscreenIntegrationPlugin)
    add_test(NAME material_legend COMMAND tst_material_legend -platform offscreen)
else()
    add_test(NAME material_legend COMMAND tst_material_legend)
endif()

# LegendPanel stacks the three legends; the BC reset it publishes is what the viewport replaces its map with.
add_executable(tst_legend_panel tst_legend_panel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/LegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/MaterialLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/BoundaryLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellClassifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/BaseLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/LegendItemWidget.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/LegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/MaterialLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/BoundaryLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/WellLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/BaseLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/LegendItemWidget.h)
target_include_directories(tst_legend_panel PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_legend_panel PRIVATE Qt6::Widgets Qt6::Test Module Model)

add_executable(tst_materials_panel tst_materials_panel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/MaterialsPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/MaterialPropertiesDialog.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/MaterialsPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/MaterialPropertiesDialog.h)
target_include_directories(tst_materials_panel PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_materials_panel PRIVATE Qt6::Widgets Qt6::Test Module Model)

add_executable(tst_stress_panel tst_stress_panel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/StressPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellAssignDialog.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/StressPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/WellAssignDialog.h)
target_include_directories(tst_stress_panel PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_stress_panel PRIVATE Qt6::Widgets Qt6::Charts Qt6::Test Module Model)

foreach(tgt tst_legend_panel tst_materials_panel tst_stress_panel)
    if(TARGET Qt6::QOffscreenIntegrationPlugin)
        add_test(NAME ${tgt} COMMAND ${tgt} -platform offscreen)
    else()
        add_test(NAME ${tgt} COMMAND ${tgt})
    endif()
endforeach()

# Every test must run from a clean build with no PATH setup and no missing-DLL dialog, so the build
# copies the runtime DLLs of all tests (Qt, Qt Test, VTK, ...) and the Qt platform plugins beside them.
# One shared target, not a step per test: parallel links copying the same DLL fail with "Permission denied".
# The app deploys only qwindows into binaries/Release/platforms, and a local platforms folder hides
# the Qt install's plugins, so put qwindows and (for headless widget tests) qoffscreen there too.
set(TEST_TARGETS tst_vsp_roundtrip tst_project_edits tst_simulation_runner tst_grid_coloring tst_grid_layers
    tst_well_classifier tst_selection_controller tst_material_legend tst_legend_panel tst_materials_panel
    tst_stress_panel)
set(TEST_DLLS)
foreach(tgt ${TEST_TARGETS})
    list(APPEND TEST_DLLS $<TARGET_RUNTIME_DLLS:${tgt}>)
endforeach()
set(TEST_PLUGINS $<TARGET_FILE:Qt6::QWindowsIntegrationPlugin>)
if(TARGET Qt6::QOffscreenIntegrationPlugin)
    list(APPEND TEST_PLUGINS $<TARGET_FILE:Qt6::QOffscreenIntegrationPlugin>)
endif()

# These are not all represented by imported targets: MKL also loads CPU-specific DLLs at runtime.
set(TEST_BASE_DLLS $<TARGET_FILE:Qt6::Test>)
if(WIN32 AND CMAKE_Fortran_COMPILER_ID MATCHES "Intel")
    get_filename_component(INTEL_COMPILER_DIR "${CMAKE_Fortran_COMPILER}" DIRECTORY)
    list(APPEND TEST_BASE_DLLS "${INTEL_COMPILER_DIR}/libmmd.dll"
         "${INTEL_COMPILER_DIR}/libifcoremd.dll" "${INTEL_COMPILER_DIR}/libifportMD.dll"
         "${INTEL_COMPILER_DIR}/libiomp5md.dll" "${INTEL_COMPILER_DIR}/svml_dispmd.dll")
    file(GLOB MKL_CPU_DLLS "${MKL_ROOT}/bin/mkl_avx*.dll" "${MKL_ROOT}/bin/mkl_def*.dll"
         "${MKL_ROOT}/bin/mkl_vml_*.dll")
    list(APPEND TEST_BASE_DLLS $<TARGET_FILE:MKL::mkl_intel_thread> $<TARGET_FILE:MKL::mkl_core> ${MKL_CPU_DLLS})
endif()
add_custom_target(test_runtime_base
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/platforms
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${TEST_PLUGINS} ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/platforms
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${TEST_BASE_DLLS} ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
    COMMAND_EXPAND_LISTS)
foreach(tgt ${TEST_TARGETS})
    add_dependencies(${tgt} test_runtime_base)
endforeach()
# RUNSLE3D also deploys libmmd; serialize its copy against test_runtime_base.
if(TARGET RUNSLE3D)
    add_dependencies(RUNSLE3D test_runtime_base)
endif()
# VSaft3.exe needs the same runtime (TARGET_RUNTIME_DLLS misses VTK's private dependencies, so take the whole VTK bin).
add_dependencies(VSaft3 test_runtime_base)
file(GLOB VTK_RUNTIME_DLLS "${VTK_DIR}/../../../bin/*.dll")
add_custom_target(test_runtime ALL DEPENDS ${TEST_TARGETS} VSaft3
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${TEST_DLLS} $<TARGET_RUNTIME_DLLS:VSaft3> ${VTK_RUNTIME_DLLS}
        ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
    COMMAND_EXPAND_LISTS)

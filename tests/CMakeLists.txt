cmake_minimum_required(VERSION 3.24)

# Qt Test targets, registered with ctest. Run: ctest --test-dir build/<preset> -C Release
add_executable(tst_vsp_roundtrip tst_vsp_roundtrip.cpp)
target_compile_definitions(tst_vsp_roundtrip PRIVATE
    VSAFT_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
target_link_libraries(tst_vsp_roundtrip PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME vsp_roundtrip COMMAND tst_vsp_roundtrip)

# Project edits (undo/redo) through ProjectManager: Module only, no GUI.
add_executable(tst_project_edits tst_project_edits.cpp)
target_link_libraries(tst_project_edits PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME project_edits COMMAND tst_project_edits)

add_executable(tst_history_clearing_edit tst_history_clearing_edit.cpp)
target_link_libraries(tst_history_clearing_edit PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME history_clearing_edit COMMAND tst_history_clearing_edit)

add_executable(tst_edit_kinds tst_edit_kinds.cpp)
target_link_libraries(tst_edit_kinds PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME edit_kinds COMMAND tst_edit_kinds)

add_executable(tst_publish_simulation_input tst_publish_simulation_input.cpp)
target_link_libraries(tst_publish_simulation_input PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME publish_simulation_input COMMAND tst_publish_simulation_input)

add_executable(tst_cell_provenance tst_cell_provenance.cpp)
target_link_libraries(tst_cell_provenance PRIVATE Qt6::Core Qt6::Test Module)
target_include_directories(tst_cell_provenance PRIVATE ${PROJECT_SOURCE_DIR}/Module/src)
add_test(NAME cell_provenance COMMAND tst_cell_provenance)

add_executable(tst_axis_map tst_axis_map.cpp)
target_link_libraries(tst_axis_map PRIVATE Qt6::Core Qt6::Test Module)
target_include_directories(tst_axis_map PRIVATE ${PROJECT_SOURCE_DIR}/Module/src)
add_test(NAME axis_map COMMAND tst_axis_map)

add_executable(tst_well_node_map tst_well_node_map.cpp)
target_link_libraries(tst_well_node_map PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME well_node_map COMMAND tst_well_node_map)

add_executable(tst_hydro_properties tst_hydro_properties.cpp)
target_link_libraries(tst_hydro_properties PRIVATE Qt6::Core Qt6::Test Model)
add_test(NAME hydro_properties COMMAND tst_hydro_properties)

add_executable(tst_refinement_level tst_refinement_level.cpp)
target_link_libraries(tst_refinement_level PRIVATE Qt6::Core Qt6::Test Model)
add_test(NAME refinement_level COMMAND tst_refinement_level)

add_executable(tst_grid_axis tst_grid_axis.cpp)
target_link_libraries(tst_grid_axis PRIVATE Qt6::Core Qt6::Test Model)
add_test(NAME grid_axis COMMAND tst_grid_axis)

add_executable(tst_hard_data tst_hard_data.cpp)
target_link_libraries(tst_hard_data PRIVATE Qt6::Core Qt6::Test Model)
add_test(NAME hard_data COMMAND tst_hard_data)

add_executable(tst_random_field_grid tst_random_field_grid.cpp)
target_link_libraries(tst_random_field_grid PRIVATE Qt6::Core Qt6::Test Model)
add_test(NAME random_field_grid COMMAND tst_random_field_grid)

add_executable(tst_simulation_eligibility tst_simulation_eligibility.cpp)
target_link_libraries(tst_simulation_eligibility PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME simulation_eligibility COMMAND tst_simulation_eligibility)

add_executable(tst_simulation_material_rows tst_simulation_material_rows.cpp)
target_link_libraries(tst_simulation_material_rows PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME simulation_material_rows COMMAND tst_simulation_material_rows)

# SelectionEdit is plain C++ over ProjectManager; the picks and the boundary test are passed in.
add_executable(tst_selection_edit tst_selection_edit.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SelectionEdit.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridLayers.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/SelectionEdit.h)
target_include_directories(tst_selection_edit PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_selection_edit PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME selection_edit COMMAND tst_selection_edit)

# The dialog sources are compiled in directly: they live in the VSaft3 executable.
add_executable(tst_simulation_runner tst_simulation_runner.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/DialogSizing.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SimulationRunner.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SolverExecution.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/SimulationRunner.h)
target_include_directories(tst_simulation_runner PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_simulation_runner PRIVATE Qt6::Widgets Qt6::Test)
# Loaded in-process by the Sle3dDllExecution test in place of the real SLE3D.dll.
add_library(fake_sle3d SHARED fake_sle3d.cpp)
add_dependencies(tst_simulation_runner fake_sle3d)
target_compile_definitions(tst_simulation_runner PRIVATE FAKE_SLE3D_PATH="$<TARGET_FILE:fake_sle3d>")
add_test(NAME simulation_runner COMMAND tst_simulation_runner)

add_executable(tst_grid_coloring tst_grid_coloring.cpp ${PROJECT_SOURCE_DIR}/GUI/src/GridColoring.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridLayers.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridRenderer.cpp)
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

add_executable(tst_view_panel tst_view_panel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ViewPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridLayers.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/ViewPanel.h)
target_include_directories(tst_view_panel PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_view_panel PRIVATE Qt6::Widgets Qt6::Test)

# WellClassifier has no VTK code; Model supplies the Stress it reads.
add_executable(tst_well_classifier tst_well_classifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellClassifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/WellClassifier.h)
target_include_directories(tst_well_classifier PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_well_classifier PRIVATE Qt6::Core Qt6::Gui Qt6::Test Model)
add_test(NAME well_classifier COMMAND tst_well_classifier)

add_executable(tst_well_series tst_well_series.cpp)
target_link_libraries(tst_well_series PRIVATE Qt6::Core Qt6::Test Model)
add_test(NAME well_series COMMAND tst_well_series)

add_executable(tst_well_assignment_session tst_well_assignment_session.cpp)
target_link_libraries(tst_well_assignment_session PRIVATE Qt6::Core Qt6::Test Module)
add_test(NAME well_assignment_session COMMAND tst_well_assignment_session)

add_executable(tst_time_series_csv tst_time_series_csv.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/TimeSeriesCsv.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/TimeSeriesCsv.h)
target_include_directories(tst_time_series_csv PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_time_series_csv PRIVATE Qt6::Core Qt6::Test Model)
add_test(NAME time_series_csv COMMAND tst_time_series_csv)

add_executable(tst_selection_controller tst_selection_controller.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SelectionController.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/SelectionController.h)
target_include_directories(tst_selection_controller PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_selection_controller PRIVATE Qt6::Gui Qt6::Test)
add_test(NAME selection_controller COMMAND tst_selection_controller)

add_executable(tst_picking_service tst_picking_service.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/PickingService.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridLayers.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridRenderer.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SelectionController.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/SelectionController.h)
target_include_directories(tst_picking_service PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_picking_service PRIVATE Qt6::Gui Qt6::Test Model VTK::RenderingCore VTK::FiltersCore VTK::FiltersGeometry)
add_test(NAME picking_service COMMAND tst_picking_service)

add_executable(tst_vtk_view tst_vtk_view.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ViewStateIO.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ViewSettingsFile.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ViewPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/LegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/MaterialLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/BoundaryLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/BaseLegendPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/LegendItemWidget.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/ViewPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/LegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/MaterialLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/BoundaryLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/WellLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/BaseLegendPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/LegendItemWidget.h
    ${PROJECT_SOURCE_DIR}/GUI/src/VTKView.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SelectionEdit.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridLayers.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellClassifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/SelectionController.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/PickingService.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridColoring.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridRenderer.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/Overlays.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/PointerTool.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/Hover.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WorldAxes.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellVisualizer.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/VTKView.h)
target_include_directories(tst_vtk_view PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_vtk_view PRIVATE Qt6::Widgets Qt6::Test Module Model
    VTK::CommonCore VTK::CommonDataModel VTK::FiltersCore VTK::FiltersGeometry
    VTK::FiltersExtraction VTK::FiltersGeneral VTK::InteractionStyle VTK::InteractionWidgets
    VTK::RenderingAnnotation VTK::RenderingCore VTK::RenderingOpenGL2 VTK::RenderingUI VTK::GUISupportQt)
add_test(NAME vtk_view COMMAND tst_vtk_view)

get_target_property(MAIN_WINDOW_TEST_SOURCES VSaft3 SOURCES)
list(REMOVE_ITEM MAIN_WINDOW_TEST_SOURCES src/main.cpp)
list(TRANSFORM MAIN_WINDOW_TEST_SOURCES PREPEND "${PROJECT_SOURCE_DIR}/GUI/")
add_executable(tst_project_workflow tst_project_workflow.cpp ${MAIN_WINDOW_TEST_SOURCES})
target_include_directories(tst_project_workflow PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(tst_project_workflow PRIVATE Qt6::Widgets Qt6::Charts Qt6::Test Module Model
    VTK::CommonCore VTK::CommonDataModel VTK::FiltersCore VTK::FiltersGeometry
    VTK::FiltersExtraction VTK::FiltersGeneral VTK::InteractionStyle VTK::InteractionWidgets
    VTK::RenderingAnnotation VTK::RenderingCore VTK::RenderingOpenGL2 VTK::RenderingUI VTK::GUISupportQt)
add_test(NAME project_workflow COMMAND tst_project_workflow)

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
    ${PROJECT_SOURCE_DIR}/GUI/src/ProjectRefreshNotifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/ProjectRefreshNotifier.h
    ${PROJECT_SOURCE_DIR}/GUI/src/MaterialsPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/DialogSizing.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/MaterialPropertiesDialog.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/MaterialsPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/MaterialPropertiesDialog.h)
target_include_directories(tst_materials_panel PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_materials_panel PRIVATE Qt6::Widgets Qt6::Test Module Model)

add_executable(tst_initial_condition_table tst_initial_condition_table.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/DialogSizing.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/InitialConditionTableDialog.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/InitialConditionTableDialog.h)
target_include_directories(tst_initial_condition_table PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_initial_condition_table PRIVATE Qt6::Widgets Qt6::Test Module Model)

add_executable(tst_grid_panel tst_grid_panel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ProjectRefreshNotifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/ProjectRefreshNotifier.h
    ${PROJECT_SOURCE_DIR}/GUI/src/GridPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/GridDialog.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/GridPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/GridDialog.h)
target_include_directories(tst_grid_panel PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_grid_panel PRIVATE Qt6::Widgets Qt6::Test Module Model)

add_executable(tst_bc_manager_panel tst_bc_manager_panel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ProjectRefreshNotifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/ProjectRefreshNotifier.h
    ${PROJECT_SOURCE_DIR}/GUI/src/BCManagerPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/DialogSizing.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/BCDefinitionDialog.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/BCManagerPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/BCDefinitionDialog.h)
target_include_directories(tst_bc_manager_panel PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_compile_definitions(tst_bc_manager_panel PRIVATE VSAFT_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
target_link_libraries(tst_bc_manager_panel PRIVATE Qt6::Widgets Qt6::Test Module Model)

add_executable(tst_project_status_bar tst_project_status_bar.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ProjectStatusBar.cpp)
target_include_directories(tst_project_status_bar PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_project_status_bar PRIVATE Qt6::Widgets Qt6::Test)

add_executable(tst_stress_panel tst_stress_panel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ProjectRefreshNotifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/ProjectRefreshNotifier.h
    ${PROJECT_SOURCE_DIR}/GUI/src/StressPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/DialogSizing.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellAssignDialog.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/WellPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/src/TimeSeriesCsv.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/WellClassifier.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/StressPanel.h
    ${PROJECT_SOURCE_DIR}/GUI/include/WellAssignDialog.h)
target_include_directories(tst_stress_panel PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_stress_panel PRIVATE Qt6::Widgets Qt6::Charts Qt6::Test Module Model)

add_executable(tst_dialog_sizing tst_dialog_sizing.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/DialogSizing.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/DialogSizing.h)
target_include_directories(tst_dialog_sizing PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_dialog_sizing PRIVATE Qt6::Widgets Qt6::Test)

add_executable(tst_info_panel tst_info_panel.cpp ${PROJECT_SOURCE_DIR}/GUI/src/InfoPanel.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/InfoPanel.h)
target_include_directories(tst_info_panel PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_info_panel PRIVATE Qt6::Widgets Qt6::Test)

add_executable(tst_theme_ink tst_theme_ink.cpp ${PROJECT_SOURCE_DIR}/GUI/src/ThemeLoader.cpp)
target_include_directories(tst_theme_ink PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_compile_definitions(tst_theme_ink PRIVATE VSAFT_STYLES_DIR="${PROJECT_SOURCE_DIR}/GUI/styles")
target_link_libraries(tst_theme_ink PRIVATE Qt6::Widgets Qt6::Test)

foreach(tgt tst_legend_panel tst_materials_panel tst_stress_panel tst_initial_condition_table tst_project_status_bar tst_view_panel tst_grid_panel tst_bc_manager_panel tst_dialog_sizing tst_theme_ink tst_info_panel)
    if(TARGET Qt6::QOffscreenIntegrationPlugin)
        add_test(NAME ${tgt} COMMAND ${tgt} -platform offscreen)
    else()
        add_test(NAME ${tgt} COMMAND ${tgt})
    endif()
endforeach()

# Solver routine called directly through the SLE3D import library.
add_executable(tst_material_corners tst_material_corners.cpp)
target_link_libraries(tst_material_corners PRIVATE SLE3D)
add_test(NAME material_corners COMMAND tst_material_corners)
add_executable(tst_fwdobs_inverse tst_fwdobs_inverse.cpp)
target_link_libraries(tst_fwdobs_inverse PRIVATE SLE3D)
add_test(NAME fwdobs_inverse COMMAND tst_fwdobs_inverse)
add_executable(tst_well_markers_3d tst_well_markers_3d.cpp)
target_link_libraries(tst_well_markers_3d PRIVATE SLE3D)
add_test(NAME well_markers_3d COMMAND tst_well_markers_3d)

# Input files exported by Module must pass SLE3D's own check_input.
add_executable(tst_tecplot_results tst_tecplot_results.cpp)
target_include_directories(tst_tecplot_results PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_compile_definitions(tst_tecplot_results PRIVATE VSAFT_MACRO_DIR="${PROJECT_SOURCE_DIR}/GUI/macros" VSAFT_SOLVER_SRC_DIR="${PROJECT_SOURCE_DIR}/SLE3D/src")
target_link_libraries(tst_tecplot_results PRIVATE Qt6::Core Qt6::Test)
add_test(NAME tecplot_results COMMAND tst_tecplot_results)

# The path owner: settings and the registry fallback, with the lookup faked.
add_executable(tst_tecplot_launcher tst_tecplot_launcher.cpp
    ${PROJECT_SOURCE_DIR}/GUI/src/TecplotLauncher.cpp
    ${PROJECT_SOURCE_DIR}/GUI/include/TecplotLauncher.h)
target_include_directories(tst_tecplot_launcher PRIVATE ${PROJECT_SOURCE_DIR}/GUI/include)
target_link_libraries(tst_tecplot_launcher PRIVATE Qt6::Widgets Qt6::Test)
add_test(NAME tecplot_launcher COMMAND tst_tecplot_launcher)

add_executable(tst_input_contract tst_input_contract.cpp)
target_compile_definitions(tst_input_contract PRIVATE
    VSAFT_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    VSAFT_SOLUTE_TRANSPORT_CASE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/3D-HERTO-N1")
target_link_libraries(tst_input_contract PRIVATE Qt6::Core Qt6::Test Module SLE3D)
add_test(NAME input_contract COMMAND tst_input_contract)

# All standalone test builds deploy the same runtime as the app and solver.
set(TEST_TARGETS tst_vsp_roundtrip tst_project_edits tst_history_clearing_edit tst_edit_kinds tst_publish_simulation_input
    tst_simulation_eligibility tst_selection_edit tst_simulation_runner tst_grid_coloring tst_grid_layers
    tst_well_classifier tst_time_series_csv tst_selection_controller tst_material_legend tst_legend_panel tst_materials_panel
    tst_stress_panel tst_picking_service tst_initial_condition_table tst_project_status_bar tst_view_panel tst_grid_panel
    tst_bc_manager_panel tst_vtk_view tst_project_workflow tst_material_corners tst_fwdobs_inverse tst_well_markers_3d tst_input_contract tst_tecplot_results tst_tecplot_launcher tst_cell_provenance tst_axis_map tst_hydro_properties tst_refinement_level tst_random_field_grid tst_grid_axis tst_hard_data
    tst_simulation_material_rows tst_well_series tst_well_assignment_session tst_well_node_map tst_dialog_sizing tst_theme_ink tst_info_panel)
if(TARGET runtime_deploy)
    foreach(tgt ${TEST_TARGETS})
        add_dependencies(${tgt} runtime_deploy)
    endforeach()
endif()

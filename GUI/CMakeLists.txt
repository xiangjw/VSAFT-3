cmake_minimum_required(VERSION 3.24)
project(GUI LANGUAGES CXX)

# GUI sources
set(GUI_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindowUI.cpp
    src/WorkflowGuide.cpp
    src/MainWindowSlots.cpp
    src/VTKView.cpp
    src/GridLayers.cpp
    src/WellClassifier.cpp
    src/SelectionController.cpp
    src/PickingService.cpp
    src/GridColoring.cpp
    src/GridRenderer.cpp
    src/Overlays.cpp
    src/PointerTool.cpp
    src/Hover.cpp
    src/WorldAxes.cpp
    src/WellVisualizer.cpp
    src/GridDialog.cpp
    src/BCManagerPanel.cpp
    src/MaterialsPanel.cpp
    src/ViewPanel.cpp
    src/InfoPanel.cpp
    src/LegendPanel.cpp
    src/GridPanel.cpp
    src/SettingsPanel.cpp
    src/InitialConditionPanel.cpp
    src/InitialConditionTableDialog.cpp
    src/WellPanel.cpp
    src/StressPanel.cpp
    src/WellAssignDialog.cpp
    src/HardDataPanel.cpp
    src/ControlPanel.cpp
    src/AboutDialog.cpp
    src/MaterialPropertiesDialog.cpp
    src/BCDefinitionDialog.cpp
    src/LegendItemWidget.cpp
    src/BaseLegendPanel.cpp
    src/MaterialLegendPanel.cpp
    src/BoundaryLegendPanel.cpp
    src/WellLegendPanel.cpp
    src/SimulationRunner.cpp
    src/TecplotLauncher.cpp
    src/ThemeLoader.cpp
    src/ProjectViewState.cpp
    src/ViewSettingsFile.cpp
    src/ViewStateIO.cpp
    src/MainWindowMenus.cpp
    src/MainWindowFile.cpp
    src/SelectionAssign.cpp
    src/SolverRunner.cpp
    src/PropertyLegendWidget.cpp 
    src/PropertyLegendDialog.cpp
)

# GUI headers
set(GUI_HEADERS
    include/MainWindow.h
    include/WorkflowGuide.h
    include/VTKView.h
    include/GridLayers.h
    include/WellClassifier.h
    include/SelectionController.h
    include/PickingService.h
    include/GridColoring.h
    include/GridRenderer.h
    include/Overlays.h
    include/Hover.h
    include/WorldAxes.h
    include/WellVisualizer.h
    include/GridDialog.h
    include/BCManagerPanel.h
    include/MaterialsPanel.h
    include/ViewPanel.h
    include/InfoPanel.h
    include/LegendPanel.h
    include/GridPanel.h
    include/SettingsPanel.h
    include/InitialConditionPanel.h
    include/InitialConditionTableDialog.h
    include/WellPanel.h
    include/StressPanel.h
    include/WellAssignDialog.h
    include/HardDataPanel.h
    include/ControlPanel.h
    include/AboutDialog.h
    include/MaterialPropertiesDialog.h
    include/BCDefinitionDialog.h
    include/Types.h
    include/LegendItemWidget.h
    include/BaseLegendPanel.h
    include/MaterialLegendPanel.h
    include/BoundaryLegendPanel.h
    include/WellLegendPanel.h
    include/SimulationRunner.h
    include/TecplotLauncher.h
    include/ThemeLoader.h
    include/ProjectViewState.h
    include/ViewSettingsFile.h
    include/ViewStateIO.h
    include/SelectionAssign.h
    include/SolverRunner.h
    include/PropertyLegendWidget.h 
    include/PropertyLegendDialog.h
)

# Resources
set(GUI_RESOURCES
    resources.qrc
)

# Create executable
add_executable(VSaft3
    ${GUI_SOURCES}
    ${GUI_HEADERS}
    ${GUI_RESOURCES}
)

# GUI loads SLE3D.dll at run time through QLibrary, so build it first
add_dependencies(VSaft3 SLE3D)

# Include directories
target_include_directories(VSaft3
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/Model/include
        ${CMAKE_SOURCE_DIR}/Module/include
        ${CMAKE_BINARY_DIR}/generated
)

# Link libraries
target_link_libraries(VSaft3
    PRIVATE
        Module
        Model
        Qt6::Widgets
        Qt6::Charts
        VTK::CommonCore
        VTK::CommonDataModel
        VTK::FiltersCore
        VTK::FiltersGeometry
        VTK::FiltersExtraction
        VTK::FiltersGeneral
        VTK::InteractionStyle
        VTK::InteractionWidgets
        VTK::RenderingAnnotation
        VTK::RenderingCore
        VTK::RenderingOpenGL2
        VTK::RenderingUI
        VTK::GUISupportQt
)


# Windows-specific settings
if(WIN32)
    # Add application icon
    target_sources(VSaft3 PRIVATE app.rc)
    
    # GUI application (no console window)
    set_target_properties(VSaft3 PROPERTIES
        WIN32_EXECUTABLE TRUE
        OUTPUT_NAME "VSaft3"
        DEBUG_POSTFIX ""
    )
    
    # Post-build: Copy DLLs to executable directory
    add_custom_command(TARGET VSaft3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Model>
            $<TARGET_FILE_DIR:VSaft3>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Module>
            $<TARGET_FILE_DIR:VSaft3>
        COMMENT "Copying dependency DLLs to output directory"
    )
    
    # Note: No FFTW DLL copying needed since we're using static linking
endif()

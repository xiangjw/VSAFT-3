cmake_minimum_required(VERSION 3.24)
project(GUI LANGUAGES CXX)

# GUI sources
set(GUI_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindowUI.cpp
    src/MainWindowSlots.cpp
    src/VTKView.cpp
    src/SelectionManager.cpp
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
    src/Random3D.cpp
)

# GUI headers
set(GUI_HEADERS
    include/MainWindow.h
    include/VTKView.h
    include/SelectionManager.h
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
    include/Random3D.h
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
        VTK::RenderingCore
        VTK::RenderingOpenGL2
        VTK::RenderingUI
        VTK::GUISupportQt
)

# Add FFTW support if available (static linking, double precision only)
if(FFTW_FOUND)
    target_compile_definitions(VSaft3 PRIVATE 
        USE_FFTW
        FFTW_NO_DLL  # Indicate static linking
    )
    
    # Add FFTW include directory
    target_include_directories(VSaft3 PRIVATE
        ${CMAKE_SOURCE_DIR}/fftw
        ${CMAKE_SOURCE_DIR}/fftw/api
    )
    
    # Link FFTW static library (double precision only)
    if(TARGET FFTW3::fftw3)
        target_link_libraries(VSaft3 PRIVATE FFTW3::fftw3)
        message(STATUS "GUI: FFTW support enabled (static, double precision)")
    endif()
endif()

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
    
    # Resolve Intel compiler math library conflict with VTK
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Intel" OR CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM")
        # VTK uses libmmdd.lib, but Intel compiler also links libm.lib
        # Both define the same math functions (ceilf, floorf, etc.)
        # Use /FORCE:MULTIPLE to allow the linker to pick the first definition
        # Pass through compiler driver with -Xlinker or /link prefix
        target_link_options(VSaft3 PRIVATE 
            "LINKER:/FORCE:MULTIPLE"
        )
        message(STATUS "GUI: Using LINKER:/FORCE:MULTIPLE to resolve libm.lib vs libmmdd.lib conflicts")
    endif()
    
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


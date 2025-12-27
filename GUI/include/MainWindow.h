#pragma once

#include <QMainWindow>
#include "Types.h"

// Forward declarations
class QAction;
class VTKView;
class BCManagerPanel;
class MaterialsPanel;
class ResultsPanel;
class InfoPanel;
class LegendPanel;
class GridPanel;
class ViewPanel;
class SettingsPanel;
class InitialConditionPanel;
class QComboBox;
class WellPanel;
class ControlPanel;
class StressPanel;
class HardDataPanel;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    // File menu
    void onNewProject();
    void onOpenProject();
    void onSaveProject();
    void onSaveAsProject();
    
    // Edit menu
    void onEditBoundary();
    void onEditMaterials();
    void onEditWell();           // NEW
    void onEditPump();           // NEW
    void onEditMonitoring();     // NEW
    void onEditObservation();    // NEW
    void onEditHardData();       // NEW
    void onEditGroup();          // NEW
    
    // View menu
    void onResetView();
    void onToggleWireframe(bool enabled);
    void onToggleEdges(bool enabled);
    void onSetView(ViewDirection direction);
    
    // Theme menu
    void onThemeDefault();
    void onThemeDark();
    void onThemeBlue();
    
    // Analysis menu
    void onRunSimulation();
    void onSimulationSettings();
    
    // Result menu - Forward
    void onStatePlot();          // NEW
    void onPropertyPlot();       // NEW
    void onStateContourPlot();   // NEW
    
    // Result menu - Inverse
    void onConductivityPlot();   // NEW
    void onStoragePlot();        // NEW
    void onMeanPlot();           // NEW
    void onOtherPlot();          // NEW
    void onHeadPlot();           // NEW
    void onDrawdownPlot();       // NEW
    void onScatterPlot();        // NEW
    void onIterationPlot();      // NEW
    
    // Help menu
    void onTecplotDirectory();   // NEW
    void onUserGuide();

private:
    // UI Creation methods (defined in MainWindowUI.cpp)
    void createMenus();
    void createToolbar();
    void createStatusBar();
    void createLayout();
    
    // Settings persistence
    void readSettings();
    void writeSettings();
    void setProgramInfo();
    
    // Dialogs
    void showNewGridDialog();
    
    // Theme management
    void applyTheme(const QString& themeName);
    void loadStyleSheet(const QString& resourcePath);

    // UI components - Made protected so UI file can access
protected:
    VTKView* vtkView_{nullptr};
    GridPanel* gridPanel_{nullptr};
    BCManagerPanel* bcPanel_{nullptr};
    MaterialsPanel* materialsPanel_{nullptr};
    ViewPanel* viewPanel_{nullptr};
    SettingsPanel* settingsPanel_{nullptr};
    InitialConditionPanel* initialConditionPanel_{nullptr};
    ResultsPanel* resultsPanel_{nullptr};
    InfoPanel* infoPanel_{nullptr};
    LegendPanel* legendPanel_{nullptr};
    WellPanel* wellPanel_{nullptr};
    ControlPanel* controlPanel_{nullptr};
    StressPanel* stressPanel_{nullptr};
    HardDataPanel* hardDataPanel_{nullptr};
    
    // Quick assignment combos
    QComboBox* materialCombo_{nullptr};
    QComboBox* bcCombo_{nullptr};
    
    // Actions
    QAction* actSave_{nullptr};
    QAction* actSaveAs_{nullptr};
    QAction* actRun_{nullptr};
    
    // Theme actions
    QAction* actThemeDefault_{nullptr};
    QAction* actThemeDark_{nullptr};
    QAction* actThemeBlue_{nullptr};
    
    // Shared material definitions
    std::vector<MaterialDef> materialDefs_;
    
    // Current state
    QString currentTheme_{"default"};
    QString currentFile_;
    QString tecPlotDir_;
    bool isDirty_{false};
};

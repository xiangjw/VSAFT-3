#pragma once

#include <QMainWindow>
#include "Types.h"

// Forward declarations
class QAction;
class VTKView;
class BCManagerPanel;
class MaterialsPanel;
class PropertiesPanel;
class ResultsPanel;
class InfoPanel;
class LegendPanel;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    // File menu
    void onNewProject();
    void onOpenProject();
    void onSaveProject();
    void onSaveAsProject();
    
    // Edit menu
    void onEditBoundary();
    void onEditMaterials();
    
    // View menu
    void onResetView();
    void onToggleWireframe(bool enabled);
    void onToggleEdges(bool enabled);
    void onSetView(ViewDirection direction);
    
    // Analysis menu
    void onRunSimulation();
    void onSimulationSettings();
    
    // Help menu
    void onUserGuide();

private:
    void createMenus();
    void createToolbar();
    void createStatusBar();
    void createLayout();
    
    // Show new grid dialog (called by both New Project and explicit grid creation)
    void showNewGridDialog();

    // UI components
    VTKView* vtkView_{nullptr};
    BCManagerPanel* bcPanel_{nullptr};
    MaterialsPanel* materialsPanel_{nullptr};
    PropertiesPanel* propPanel_{nullptr};
    ResultsPanel* resultsPanel_{nullptr};
    InfoPanel* infoPanel_{nullptr};
    LegendPanel* legendPanel_{nullptr};
    
    // Actions
    QAction* actSave_{nullptr};
    QAction* actSaveAs_{nullptr};
    QAction* actRun_{nullptr};
    
    // Shared material definitions (for compatibility with existing VTKView)
    std::vector<MaterialDef> materialDefs_;
};

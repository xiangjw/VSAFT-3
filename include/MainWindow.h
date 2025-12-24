#pragma once
#include <QMainWindow>
#include <vector>
#include "Types.h"

class VTKView;
class BCManagerPanel;
class MaterialsPanel;
class PropertiesPanel;
class ResultsPanel;
class InfoPanel;
class LegendPanel;
class QAction;

enum class ViewDirection { Top, Bottom, Front, Back, Left, Right };

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    // Provide access to materials for export and other operations
    const std::vector<MaterialDef>& getMaterials() const { return materialDefs_; }
    std::vector<MaterialDef>* getMaterialsPtr() { return &materialDefs_; }

private:
    void createMenus();
    void createToolbar();
    void createStatusBar();
    void createLayout();

    // File menu slots
    void onNewProject();
    void onOpenProject();
    void onSaveProject();
    void onSaveAsProject();
    void onNewGrid();
    
    // Edit menu slots
    void onEditBoundary();
    void onEditMaterials();
    
    // View menu slots
    void onResetView();
    void onToggleWireframe(bool enabled);
    void onToggleEdges(bool enabled);
    void onSetView(ViewDirection direction);
    
    // Analysis menu slots
    void onRunSimulation();
    void onSimulationSettings();
    
    // Help menu slots
    void onUserGuide();

    VTKView*           vtkView_{};
    BCManagerPanel*    bcPanel_{};
    MaterialsPanel*    materialsPanel_{};
    PropertiesPanel*   propPanel_{};
    ResultsPanel*      resultsPanel_{};
    InfoPanel*         infoPanel_{};
    LegendPanel*       legendPanel_{};
    
    std::vector<MaterialDef> materialDefs_;
    
    // Menu actions that need to be enabled/disabled
    QAction* actSave_{};
    QAction* actSaveAs_{};
    QAction* actRun_{};
};

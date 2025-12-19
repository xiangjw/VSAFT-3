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

    void onNewGrid();
    void onResetView();

    VTKView* vtkView_{};
    BCManagerPanel* bcPanel_{};
    MaterialsPanel* materialsPanel_{};
    PropertiesPanel* propPanel_{};
    ResultsPanel* resultsPanel_{};
    InfoPanel* infoPanel_{};
    LegendPanel* legendPanel_{};
    
    // Application-level data
    std::vector<MaterialDef> materialDefs_;
};

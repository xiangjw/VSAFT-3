
#pragma once
#include <QMainWindow>

class VTKView;
class BCManagerPanel;
class MaterialsPanel;
class PropertiesPanel;
class ResultsPanel;
class InfoPanel;
class ClippingPanel;
class LegendPanel;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    // Central components
    VTKView* vtkView_{};
    // Left tabs
    MaterialsPanel* materialsPanel_{};
    PropertiesPanel* propPanel_{};
    ResultsPanel* resultsPanel_{};
    // Right panel
    BCManagerPanel* bcPanel_{};
    LegendPanel* legendPanel_{};
    // Bottom dock
    InfoPanel* infoPanel_{};

    // UI builders
    void createMenus();
    void createToolbar();
    void createStatusBar();
    void createLayout();

private slots:
    void onNewGrid();
    void onResetView();
};

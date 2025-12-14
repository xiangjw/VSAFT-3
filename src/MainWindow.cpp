#include "MainWindow.h"
#include "VTKView.h"
#include "BCManagerPanel.h"
#include "MaterialsPanel.h"
#include "PropertiesPanel.h"
#include "ResultsPanel.h"
#include "InfoPanel.h"
#include "ClippingPanel.h"
#include "LegendPanel.h"
#include "Types.h"
#include "AboutDialog.h"

#include <QSplitter>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QDockWidget>
#include <QInputDialog>
#include <QAction>
#include <QIcon>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    createMenus();
    createToolbar();
    createStatusBar();
    createLayout();
}


void MainWindow::createMenus() {
    // --- File ---
    auto fileMenu = menuBar()->addMenu("&File");
    auto actNewGrid = fileMenu->addAction(QIcon(":/icons/newgrid.png"), "New Grid...");
    connect(actNewGrid, &QAction::triggered, this, &MainWindow::onNewGrid);
    fileMenu->addSeparator();
    auto actExit = fileMenu->addAction(QIcon(":/icons/exit.png"), "Exit");
    connect(actExit, &QAction::triggered, this, &QWidget::close);

    // --- View ---
    auto viewMenu = menuBar()->addMenu("&View");
    auto actResetView = viewMenu->addAction(QIcon(":/icons/reset.png"), "Reset Camera");
    connect(actResetView, &QAction::triggered, this, &MainWindow::onResetView);

    // --- Tools ---
    auto toolsMenu = menuBar()->addMenu("&Tools");
    auto actFacePick = toolsMenu->addAction(QIcon(":/icons/face.png"), "Face Picking");
    auto actNodePick = toolsMenu->addAction(QIcon(":/icons/node.png"), "Node Picking");
    auto actCellPick = toolsMenu->addAction(QIcon(":/icons/cell.png"), "Cell Picking");
    connect(actFacePick, &QAction::triggered, this, [this]{ vtkView_->enableFacePicking(); statusBar()->showMessage("Face picking (Shift=add, Ctrl=remove)"); });
    connect(actNodePick, &QAction::triggered, this, [this]{ vtkView_->enableNodePicking(); statusBar()->showMessage("Node picking (Shift=add, Ctrl=remove)"); });
    connect(actCellPick, &QAction::triggered, this, [this]{ vtkView_->enableCellPicking(); statusBar()->showMessage("Cell picking (Shift=add, Ctrl=remove)"); });

    toolsMenu->addSeparator();
    toolsMenu->addAction("Select Top Faces",    this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::Top); });
    toolsMenu->addAction("Select Bottom Faces", this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::Bottom); });
    toolsMenu->addAction("Select Xmin Faces",   this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::XMin); });
    toolsMenu->addAction("Select Xmax Faces",   this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::XMax); });
    toolsMenu->addAction("Select Ymin Faces",   this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::YMin); });
    toolsMenu->addAction("Select Ymax Faces",   this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::YMax); });

    // --- Help ---
    auto helpMenu = menuBar()->addMenu("&Help");
    auto actAbout = helpMenu->addAction("About...");
    connect(actAbout, &QAction::triggered, this, [this]{
        AboutDialog dlg(this);
        // Optionally override app info (if you keep version in CMake cache or elsewhere)
        // dlg.setAppInfo("Groundwater FEA (Student)", "v0.1.0");
        dlg.exec();
    });
}


void MainWindow::createToolbar() {
    auto toolbar = addToolBar("Main Toolbar");
    toolbar->setMovable(true);
    toolbar->setFloatable(true);

    // File actions
    auto actNewGrid = toolbar->addAction(QIcon(":/icons/newgrid.png"), "New Grid");
    connect(actNewGrid, &QAction::triggered, this, &MainWindow::onNewGrid);

    auto actResetView = toolbar->addAction(QIcon(":/icons/reset.png"), "Reset View");
    connect(actResetView, &QAction::triggered, this, &MainWindow::onResetView);

    toolbar->addSeparator();

    // Picking mode toggles (exclusive behavior implemented manually)
    auto actFacePick = toolbar->addAction(QIcon(":/icons/face.png"), "Faces");
    auto actNodePick = toolbar->addAction(QIcon(":/icons/node.png"), "Nodes");
    auto actCellPick = toolbar->addAction(QIcon(":/icons/cell.png"), "Cells");
    actFacePick->setCheckable(true);
    actNodePick->setCheckable(true);
    actCellPick->setCheckable(true);

    auto setMode = [actFacePick, actNodePick, actCellPick](QAction* checked){
        actFacePick->setChecked(checked == actFacePick);
        actNodePick->setChecked(checked == actNodePick);
        actCellPick->setChecked(checked == actCellPick);
    };
    connect(actFacePick, &QAction::triggered, this, [setMode, actFacePick, this]{
        setMode(actFacePick);
        vtkView_->enableFacePicking();
        statusBar()->showMessage("Face picking (Shift=add, Ctrl=remove)");
    });
    connect(actNodePick, &QAction::triggered, this, [setMode, actNodePick, this]{
        setMode(actNodePick);
        vtkView_->enableNodePicking();
        statusBar()->showMessage("Node picking (Shift=add, Ctrl=remove)");
    });
    connect(actCellPick, &QAction::triggered, this, [setMode, actCellPick, this]{
        setMode(actCellPick);
        vtkView_->enableCellPicking();
        statusBar()->showMessage("Cell picking (Shift=add, Ctrl=remove)");
    });

    toolbar->addSeparator();

    // Quick toggles (material visualization & a sample Z clip toggle)
    auto actMatVis = toolbar->addAction("Materials");
    actMatVis->setCheckable(true);
    connect(actMatVis, &QAction::toggled, this, [this](bool on){
        vtkView_->onToggleMaterialVisualization(on);
        statusBar()->showMessage(on ? "Material visualization ON" : "Material visualization OFF");
    });

    auto actClipZ = toolbar->addAction("Clip Z");
    actClipZ->setCheckable(true);
    connect(actClipZ, &QAction::toggled, this, [this](bool on){
        vtkView_->onClipEnabled(Axis::Z, on);
        statusBar()->showMessage(on ? "Z clip enabled" : "Z clip disabled");
    });
}

void MainWindow::createStatusBar() {
    statusBar()->showMessage("Ready");
}

void MainWindow::createLayout() {
    // --- Central splitter (Left / Center / Right) ---
    auto splitter = new QSplitter(Qt::Horizontal, this);

    // Left input panel: tabs
    auto leftTabs = new QTabWidget(splitter);
    materialsPanel_ = new MaterialsPanel(leftTabs);
    propPanel_      = new PropertiesPanel(leftTabs);
    resultsPanel_   = new ResultsPanel(leftTabs);
    auto clipping   = new ClippingPanel(leftTabs);

    leftTabs->addTab(materialsPanel_, "Materials");
    leftTabs->addTab(propPanel_,      "Properties");
    leftTabs->addTab(resultsPanel_,   "Results / Model");
    leftTabs->addTab(clipping,        "Section Planes");

    // Center view
    vtkView_ = new VTKView(splitter);

    // Right panel: BC + Legends
    auto rightContainer = new QWidget(splitter);
    auto rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(0,0,0,0);
    bcPanel_ = new BCManagerPanel(rightContainer);
    legendPanel_ = new LegendPanel(rightContainer);
    rightLayout->addWidget(bcPanel_);
    rightLayout->addWidget(legendPanel_);
    rightLayout->addStretch();

    splitter->addWidget(leftTabs);
    splitter->addWidget(vtkView_);
    splitter->addWidget(rightContainer);

    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1); // center expands
    splitter->setStretchFactor(2, 0);

    setCentralWidget(splitter);

    // Info dock
    infoPanel_ = new InfoPanel(this);
    auto infoDock = new QDockWidget("Info", this);
    infoDock->setWidget(infoPanel_);
    addDockWidget(Qt::BottomDockWidgetArea, infoDock);

    // --- Wiring: Picking modes & Info ---
    connect(bcPanel_, &BCManagerPanel::signalStartFacePicking, vtkView_, &VTKView::enableFacePicking);
    connect(bcPanel_, &BCManagerPanel::signalStartNodePicking, vtkView_, &VTKView::enableNodePicking);
    connect(materialsPanel_, &MaterialsPanel::signalStartCellPicking, vtkView_, &VTKView::enableCellPicking);

    connect(vtkView_, &VTKView::signalFacePicked, bcPanel_, &BCManagerPanel::onFacePicked);
    connect(vtkView_, &VTKView::signalNodePicked, bcPanel_, &BCManagerPanel::onNodePicked);
    connect(vtkView_, &VTKView::signalFacePickedWithPos, infoPanel_, &InfoPanel::onFacePicked);
    connect(vtkView_, &VTKView::signalNodePickedWithPos, infoPanel_, &InfoPanel::onNodePicked);
    connect(vtkView_, &VTKView::signalCellPicked, materialsPanel_, &MaterialsPanel::onCellPicked);

    // Face grouping tools
    connect(bcPanel_, &BCManagerPanel::signalSelectFaceGroup, vtkView_, &VTKView::onSelectFaceGroup);

    // Materials selection & assignment
    connect(materialsPanel_, &MaterialsPanel::signalAssignMaterial, vtkView_, &VTKView::onAssignMaterialToSelection);
    connect(materialsPanel_, &MaterialsPanel::signalClearCellSelection, vtkView_, &VTKView::onClearCellSelection);
    connect(materialsPanel_, &MaterialsPanel::signalSelectCellLayers, vtkView_, &VTKView::onSelectCellLayers);
    connect(materialsPanel_, &MaterialsPanel::signalToggleMaterialVisualization, vtkView_, &VTKView::onToggleMaterialVisualization);
    connect(materialsPanel_, &MaterialsPanel::signalMaterialLibraryChanged, vtkView_, &VTKView::onMaterialLibraryChanged);

    // Materials → Legend
    connect(materialsPanel_, &MaterialsPanel::signalMaterialLibraryChanged, legendPanel_,
            [this](const std::vector<MaterialDef>& defs) { legendPanel_->setMaterials(defs); });

    // Section planes
    connect(clipping, &ClippingPanel::signalClipEnabled,  vtkView_, &VTKView::onClipEnabled);
    connect(clipping, &ClippingPanel::signalClipPosition, vtkView_, &VTKView::onClipPosition);
    connect(clipping, &ClippingPanel::signalClipFromMin,  vtkView_, &VTKView::onClipFromMin);

    // Legends → colors
    connect(legendPanel_, &LegendPanel::signalBCColorChanged,       vtkView_, &VTKView::onBCColorChanged);
    connect(legendPanel_, &LegendPanel::signalMaterialColorChanged, vtkView_, &VTKView::onMaterialColorChanged);

    // Global properties & results
    connect(propPanel_,    &PropertiesPanel::signalMaterialChanged,   vtkView_, &VTKView::onMaterialChanged);
    connect(resultsPanel_, &ResultsPanel::signalShowScalar,           vtkView_, &VTKView::onShowScalar);
    connect(resultsPanel_, &ResultsPanel::signalModelSettingsChanged, vtkView_, &VTKView::onModelSettingsChanged);
}

void MainWindow::onNewGrid() {
    bool ok = false;
    int nx = QInputDialog::getInt(this, "NX", "Number of cells in X", 10, 1, 500, 1, &ok); if (!ok) return;
    int ny = QInputDialog::getInt(this, "NY", "Number of cells in Y", 10, 1, 500, 1, &ok); if (!ok) return;
    int nz = QInputDialog::getInt(this, "NZ", "Number of cells in Z", 5, 1, 200, 1, &ok); if (!ok) return;
    double dx = QInputDialog::getDouble(this, "dx", "Cell size X (m)", 1.0, 0.001, 1e6, 3, &ok); if (!ok) return;
    double dy = QInputDialog::getDouble(this, "dy", "Cell size Y (m)", 1.0, 0.001, 1e6, 3, &ok); if (!ok) return;
    double dz = QInputDialog::getDouble(this, "dz", "Cell size Z (m)", 1.0, 0.001, 1e6, 3, &ok); if (!ok) return;
    vtkView_->buildGrid(nx, ny, nz, dx, dy, dz);
    statusBar()->showMessage("Grid created");
}

void MainWindow::onResetView() {
    vtkView_->resetCamera();
    statusBar()->showMessage("Camera reset");
}

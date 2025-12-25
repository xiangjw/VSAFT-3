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
#include "version.h"  // Add this include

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
#include <QFileDialog>
#include <QMessageBox>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Initialize with default material
    materialDefs_.push_back(MaterialDef{});
    
    createMenus();
    createToolbar();
    createStatusBar();
    createLayout();
}

void MainWindow::createMenus() {
    // --- File Menu ---
    auto fileMenu = menuBar()->addMenu("&File");
    
    const QIcon newIcon = QIcon::fromTheme("document-new", QIcon(":/icons/New.png"));
    auto actNew = fileMenu->addAction(newIcon, "&New...");
    actNew->setShortcuts(QKeySequence::New);
    actNew->setStatusTip("Create a new project");
    connect(actNew, &QAction::triggered, this, &MainWindow::onNewProject);
    
    const QIcon openIcon = QIcon::fromTheme("document-open", QIcon(":/icons/Open.png"));
    auto actOpen = fileMenu->addAction(openIcon, "&Open...");
    actOpen->setShortcuts(QKeySequence::Open);
    actOpen->setStatusTip("Open an existing project");
    connect(actOpen, &QAction::triggered, this, &MainWindow::onOpenProject);
    
    const QIcon saveIcon = QIcon::fromTheme("document-save", QIcon(":/icons/Save.png"));
    actSave_ = fileMenu->addAction(saveIcon, "&Save");
    actSave_->setShortcuts(QKeySequence::Save);
    actSave_->setStatusTip("Save project");
    actSave_->setEnabled(false);
    connect(actSave_, &QAction::triggered, this, &MainWindow::onSaveProject);
    
    const QIcon saveAsIcon = QIcon::fromTheme("document-save-as", QIcon(":/icons/Save.png"));
    actSaveAs_ = fileMenu->addAction(saveAsIcon, "Save &As...");
    actSaveAs_->setShortcuts(QKeySequence::SaveAs);
    actSaveAs_->setStatusTip("Save project under a new name");
    actSaveAs_->setEnabled(false);
    connect(actSaveAs_, &QAction::triggered, this, &MainWindow::onSaveAsProject);
    
    fileMenu->addSeparator();
    
    const QIcon exitIcon = QIcon::fromTheme("application-exit", QIcon(":/icons/exit.png"));
    auto actExit = fileMenu->addAction(exitIcon, "E&xit");
    actExit->setShortcuts(QKeySequence::Quit);
    actExit->setStatusTip("Exit the application");
    connect(actExit, &QAction::triggered, this, &QWidget::close);

    // --- Edit Menu ---
    auto editMenu = menuBar()->addMenu("&Edit");
    
    const QIcon bcIcon(":/icons/Boundary.png");
    auto actBC = editMenu->addAction(bcIcon, "&Boundary Condition");
    actBC->setStatusTip("Edit boundary conditions");
    connect(actBC, &QAction::triggered, this, &MainWindow::onEditBoundary);
    
    editMenu->addSeparator();
    
    const QIcon cutIcon = QIcon::fromTheme("edit-cut", QIcon(":/icons/Cut.png"));
    auto actCut = editMenu->addAction(cutIcon, "Cu&t");
    actCut->setShortcuts(QKeySequence::Cut);
    actCut->setStatusTip("Cut the current selection");
    
    const QIcon copyIcon = QIcon::fromTheme("edit-copy", QIcon(":/icons/Copy.png"));
    auto actCopy = editMenu->addAction(copyIcon, "&Copy");
    actCopy->setShortcuts(QKeySequence::Copy);
    actCopy->setStatusTip("Copy the current selection");
    
    const QIcon pasteIcon = QIcon::fromTheme("edit-paste", QIcon(":/icons/Paste.png"));
    auto actPaste = editMenu->addAction(pasteIcon, "&Paste");
    actPaste->setShortcuts(QKeySequence::Paste);
    actPaste->setStatusTip("Paste from clipboard");

    // --- View Menu ---
    auto viewMenu = menuBar()->addMenu("&View");
    
    auto actResetView = viewMenu->addAction(QIcon(":/icons/reset.png"), "Reset &Camera");
    actResetView->setStatusTip("Reset camera to default view");
    connect(actResetView, &QAction::triggered, this, &MainWindow::onResetView);
    
    viewMenu->addSeparator();
    
    auto actWireframe = viewMenu->addAction("&Wireframe");
    actWireframe->setCheckable(true);
    actWireframe->setChecked(false);
    actWireframe->setStatusTip("Toggle wireframe display");
    connect(actWireframe, &QAction::toggled, this, &MainWindow::onToggleWireframe);
    
    auto actEdges = viewMenu->addAction("Show &Edges");
    actEdges->setCheckable(true);
    actEdges->setChecked(true);
    actEdges->setStatusTip("Toggle edge visibility");
    connect(actEdges, &QAction::toggled, this, &MainWindow::onToggleEdges);
    
    viewMenu->addSeparator();
    
    // View submenu for standard views
    auto viewDirectionMenu = viewMenu->addMenu("Set &View");
    viewDirectionMenu->addAction("&Top",    this, [this]{ onSetView(ViewDirection::Top); });
    viewDirectionMenu->addAction("&Bottom", this, [this]{ onSetView(ViewDirection::Bottom); });
    viewDirectionMenu->addAction("&Front",  this, [this]{ onSetView(ViewDirection::Front); });
    viewDirectionMenu->addAction("B&ack",   this, [this]{ onSetView(ViewDirection::Back); });
    viewDirectionMenu->addAction("&Left",   this, [this]{ onSetView(ViewDirection::Left); });
    viewDirectionMenu->addAction("&Right",  this, [this]{ onSetView(ViewDirection::Right); });

    // --- Tools Menu ---
    auto toolsMenu = menuBar()->addMenu("&Tools");
    
    auto actFacePick = toolsMenu->addAction(QIcon(":/icons/face.png"), "&Face Picking");
    actFacePick->setStatusTip("Enable face picking mode");
    connect(actFacePick, &QAction::triggered, this, [this]{
        vtkView_->enableFacePicking(); 
        statusBar()->showMessage("Face picking (Shift=add, Ctrl=remove)"); 
    });
    
    auto actNodePick = toolsMenu->addAction(QIcon(":/icons/node.png"), "&Node Picking");
    actNodePick->setStatusTip("Enable node picking mode");
    connect(actNodePick, &QAction::triggered, this, [this]{
        vtkView_->enableNodePicking(); 
        statusBar()->showMessage("Node picking (Shift=add, Ctrl=remove)"); 
    });
    
    auto actCellPick = toolsMenu->addAction(QIcon(":/icons/cell.png"), "&Cell Picking");
    actCellPick->setStatusTip("Enable cell picking mode");
    connect(actCellPick, &QAction::triggered, this, [this]{
        vtkView_->enableCellPicking(); 
        statusBar()->showMessage("Cell picking (Shift=add, Ctrl=remove)"); 
    });

    toolsMenu->addSeparator();
    
    auto faceGroupMenu = toolsMenu->addMenu("Select Face &Groups");
    faceGroupMenu->addAction("Select &Top Faces",    this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::Top); });
    faceGroupMenu->addAction("Select &Bottom Faces", this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::Bottom); });
    faceGroupMenu->addAction("Select &Xmin Faces",   this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::XMin); });
    faceGroupMenu->addAction("Select X&max Faces",   this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::XMax); });
    faceGroupMenu->addAction("Select &Ymin Faces",   this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::YMin); });
    faceGroupMenu->addAction("Select Y&max Faces",   this, [this]{ vtkView_->onSelectFaceGroup(FaceGroup::YMax); });

    // --- Analysis Menu ---
    auto analysisMenu = menuBar()->addMenu("&Analysis");
    
    const QIcon runIcon(":/icons/Run.png");
    actRun_ = analysisMenu->addAction(runIcon, "&Run Simulation");
    actRun_->setStatusTip("Run groundwater flow simulation");
    actRun_->setEnabled(false);
    connect(actRun_, &QAction::triggered, this, &MainWindow::onRunSimulation);
    
    analysisMenu->addSeparator();
    
    auto actSettings = analysisMenu->addAction("Simulation &Settings...");
    actSettings->setStatusTip("Configure simulation settings");
    connect(actSettings, &QAction::triggered, this, &MainWindow::onSimulationSettings);

    // --- Help Menu ---
    auto helpMenu = menuBar()->addMenu("&Help");
    
    auto actUserGuide = helpMenu->addAction("&User Guide");
    actUserGuide->setStatusTip("Open user guide documentation");
    connect(actUserGuide, &QAction::triggered, this, &MainWindow::onUserGuide);
    
    helpMenu->addSeparator();
    
    auto actAbout = helpMenu->addAction("&About...");
    actAbout->setStatusTip("About this application");
    connect(actAbout, &QAction::triggered, this, [this]{
        // Format text with version from version.txt
        QString appName = QString("VSAFT3 %1").arg(VSAFT3_VERSION_STRING);
        QString fullName = QString("%1 - Groundwater Flow Analysis").arg(appName);
        QString text = QString("<h1>%1</h1>").arg(fullName);
        text += "<h2><p>     -By T.-C. Jim Yeh and Colleagues</p></h2>";
        text += "<h3><p>Web: <tt>tian.hwr.arizona.edu</tt><BR>Email: <tt>yeh@hwr.arizona.edu</tt></p>";
        text += "<p><BR>This Program uses <tt>Qt</tt><BR> https://qt-project.org/</p>";
        text += "<p>and <tt>VTK</tt><BR> https://vtk.org/</p></h3>";
        
        AboutDialog dlg(QString("About %1").arg(fullName), text, this);
        dlg.exec();
    });
}

void MainWindow::createToolbar() {
    auto toolbar = addToolBar("Main Toolbar");
    toolbar->setObjectName("MainToolBar");
    toolbar->setMovable(true);
    toolbar->setFloatable(true);

    // File actions
    auto actNew = toolbar->addAction(QIcon(":/icons/New.png"), "New");
    actNew->setStatusTip("Create a new project");
    connect(actNew, &QAction::triggered, this, &MainWindow::onNewProject);
    
    auto actOpen = toolbar->addAction(QIcon(":/icons/Open.png"), "Open");
    actOpen->setStatusTip("Open project");
    connect(actOpen, &QAction::triggered, this, &MainWindow::onOpenProject);
    
    auto actSave = toolbar->addAction(QIcon(":/icons/Save.png"), "Save");
    actSave->setStatusTip("Save project");
    connect(actSave, &QAction::triggered, this, &MainWindow::onSaveProject);

    toolbar->addSeparator();

    // Edit actions
    auto actBC = toolbar->addAction(QIcon(":/icons/Boundary.png"), "Boundary");
    actBC->setStatusTip("Edit boundary conditions");
    connect(actBC, &QAction::triggered, this, &MainWindow::onEditBoundary);
    
    auto actWell = toolbar->addAction(QIcon(":/icons/well.png"), "Well");
    actWell->setStatusTip("Edit wells");
    
    auto actPump = toolbar->addAction(QIcon(":/icons/Pump.png"), "Pump");
    actPump->setStatusTip("Edit pumping/injection");
    
    auto actMonitoring = toolbar->addAction(QIcon(":/icons/monitoring.png"), "Monitor");
    actMonitoring->setStatusTip("Edit monitoring points");
    
    auto actObservation = toolbar->addAction(QIcon(":/icons/Observation.png"), "Observe");
    actObservation->setStatusTip("Edit observation points");
    
    auto actHard = toolbar->addAction(QIcon(":/icons/hard.png"), "Hard Data");
    actHard->setStatusTip("Edit hard data");
    
    auto actGroup = toolbar->addAction(QIcon(":/icons/Group.png"), "Group");
    actGroup->setStatusTip("Edit groups");

    toolbar->addSeparator();

    // Cut/Copy/Paste
    auto actCut = toolbar->addAction(QIcon(":/icons/Cut.png"), "Cut");
    actCut->setStatusTip("Cut");
    
    auto actCopy = toolbar->addAction(QIcon(":/icons/Copy.png"), "Copy");
    actCopy->setStatusTip("Copy");
    
    auto actPaste = toolbar->addAction(QIcon(":/icons/Paste.png"), "Paste");
    actPaste->setStatusTip("Paste");

    toolbar->addSeparator();
    
    // Run simulation
    auto actRun = toolbar->addAction(QIcon(":/icons/Run.png"), "Run");
    actRun->setStatusTip("Run simulation");
    connect(actRun, &QAction::triggered, this, &MainWindow::onRunSimulation);
    
    toolbar->addSeparator();
    
    // About button with icon (matching old version)
    auto actAbout = toolbar->addAction(QIcon(":/icons/about.png"), "About");
    actAbout->setStatusTip("About");
    connect(actAbout, &QAction::triggered, this, [this]{
        QString appName = QString("VSAFT3 %1").arg(VSAFT3_VERSION_STRING);
        QString fullName = QString("%1 - Groundwater Flow Analysis").arg(appName);
        QString text = QString("<h1>%1</h1>").arg(fullName);
        text += "<h2><p>     -By T.-C. Jim Yeh and Colleagues</p></h2>";
        text += "<h3><p>Web: <tt>tian.hwr.arizona.edu</tt><BR>Email: <tt>yeh@hwr.arizona.edu</tt></p>";
        text += "<p><BR>This Program uses <tt>Qt</tt><BR> https://qt-project.org/</p>";
        text += "<p>and <tt>VTK</tt><BR> https://vtk.org/</p></h3>";
        
        AboutDialog dlg(QString("About %1").arg(fullName), text, this);
        dlg.exec();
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
    
    // Create VTKView and pass shared materials pointer
    vtkView_ = new VTKView(&materialDefs_, splitter);
    
    // Pass shared materials pointer to MaterialsPanel
    materialsPanel_ = new MaterialsPanel(&materialDefs_, leftTabs);
    propPanel_      = new PropertiesPanel(leftTabs);
    resultsPanel_   = new ResultsPanel(leftTabs);
    auto clipping   = new ClippingPanel(leftTabs);

    leftTabs->addTab(materialsPanel_, "Materials");
    leftTabs->addTab(propPanel_,      "Properties");
    leftTabs->addTab(resultsPanel_,   "Results / Model");
    leftTabs->addTab(clipping,        "Section Planes");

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
    splitter->setStretchFactor(1, 1);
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

    // Materials selection & assignment - using shared materials
    connect(materialsPanel_, &MaterialsPanel::signalAssignMaterial, vtkView_, &VTKView::onAssignMaterialToSelection);
    connect(materialsPanel_, &MaterialsPanel::signalClearCellSelection, vtkView_, &VTKView::onClearCellSelection);
    connect(materialsPanel_, &MaterialsPanel::signalSelectCellLayers, vtkView_, &VTKView::onSelectCellLayers);
    connect(materialsPanel_, &MaterialsPanel::signalMaterialsModified, vtkView_, &VTKView::onMaterialsModified);
    connect(materialsPanel_, &MaterialsPanel::signalToggleCellBoundaries, vtkView_, &VTKView::onToggleCellBoundaries);
    
    // Materials → Legend (using shared materials from MainWindow)
    connect(materialsPanel_, &MaterialsPanel::signalMaterialsModified, legendPanel_,
            [this]() { legendPanel_->setMaterials(materialDefs_); });

    // Section planes
    connect(clipping, &ClippingPanel::signalClipEnabled,  vtkView_, &VTKView::onClipEnabled);
    connect(clipping, &ClippingPanel::signalClipPosition, vtkView_, &VTKView::onClipPosition);
    connect(clipping, &ClippingPanel::signalClipFromMin,  vtkView_, &VTKView::onClipFromMin);

    // Legends → colors
    connect(legendPanel_, &LegendPanel::signalBCColorChanged, vtkView_, &VTKView::onBCColorChanged);

    // Global properties & results
    connect(propPanel_,    &PropertiesPanel::signalMaterialChanged,   vtkView_, &VTKView::onMaterialChanged);
    connect(resultsPanel_, &ResultsPanel::signalShowScalar,           vtkView_, &VTKView::onShowScalar);
    connect(resultsPanel_, &ResultsPanel::signalModelSettingsChanged, vtkView_, &VTKView::onModelSettingsChanged);

    // Info panel hover
    connect(vtkView_, &VTKView::signalCellHovered, infoPanel_, &InfoPanel::onCellHovered);
    
    // Initialize legend with current materials
    legendPanel_->setMaterials(materialDefs_);
}

// File menu handlers
void MainWindow::onNewProject() {
    // Create new project and show grid dialog
    showNewGridDialog();
}

void MainWindow::onOpenProject() {
    QString fileName = QFileDialog::getOpenFileName(this, "Open Project", 
        QString(), "VSAFT Project (*.vsp);;All Files (*.*)");
    if (!fileName.isEmpty()) {
        statusBar()->showMessage("Project opened: " + fileName, 2000);
    }
}

void MainWindow::onSaveProject() {
    statusBar()->showMessage("Project saved", 2000);
}

void MainWindow::onSaveAsProject() {
    QString fileName = QFileDialog::getSaveFileName(this, "Save Project As", 
        QString(), "VSAFT Project (*.vsp);;All Files (*.*)");
    if (!fileName.isEmpty()) {
        statusBar()->showMessage("Project saved as: " + fileName, 2000);
    }
}

void MainWindow::showNewGridDialog() {
    bool ok = false;
    int nx = QInputDialog::getInt(this, "NX", "Number of cells in X", 10, 1, 500, 1, &ok); 
    if (!ok) return;
    
    int ny = QInputDialog::getInt(this, "NY", "Number of cells in Y", 10, 1, 500, 1, &ok); 
    if (!ok) return;
    
    int nz = QInputDialog::getInt(this, "NZ", "Number of cells in Z", 5, 1, 200, 1, &ok); 
    if (!ok) return;
    
    double dx = QInputDialog::getDouble(this, "dx", "Cell size X (m)", 1.0, 0.001, 1e6, 3, &ok); 
    if (!ok) return;
    
    double dy = QInputDialog::getDouble(this, "dy", "Cell size Y (m)", 1.0, 0.001, 1e6, 3, &ok); 
    if (!ok) return;
    
    double dz = QInputDialog::getDouble(this, "dz", "Cell size Z (m)", 1.0, 0.001, 1e6, 3, &ok); 
    if (!ok) return;
    
    // Build grid using VTKView
    vtkView_->buildGrid(nx, ny, nz, dx, dy, dz);
    
    // Update legend panel with current materials
    legendPanel_->setMaterials(materialDefs_);
    
    // Enable save actions when we have a grid
    actSave_->setEnabled(true);
    actSaveAs_->setEnabled(true);
    actRun_->setEnabled(true);
    
    statusBar()->showMessage("Grid created");
}

// Edit menu handlers
void MainWindow::onEditBoundary() {
    statusBar()->showMessage("Edit boundary conditions", 2000);
}

void MainWindow::onEditMaterials() {
    statusBar()->showMessage("Edit materials", 2000);
}

// View menu handlers
void MainWindow::onResetView() {
    vtkView_->resetCamera();
    statusBar()->showMessage("Camera reset");
}

void MainWindow::onToggleWireframe(bool enabled) {
    statusBar()->showMessage(enabled ? "Wireframe enabled" : "Wireframe disabled", 2000);
}

void MainWindow::onToggleEdges(bool enabled) {
    if (vtkView_) {
        vtkView_->onToggleCellBoundaries(enabled);
        statusBar()->showMessage(enabled ? "Edges shown" : "Edges hidden", 2000);
    }
}

void MainWindow::onSetView(ViewDirection direction) {
    const char* viewNames[] = {"Top", "Bottom", "Front", "Back", "Left", "Right"};
    statusBar()->showMessage(QString("View set to: %1").arg(viewNames[static_cast<int>(direction)]), 2000);
}

// Analysis menu handlers
void MainWindow::onRunSimulation() {
    statusBar()->showMessage("Running simulation...", 2000);
}

void MainWindow::onSimulationSettings() {
    statusBar()->showMessage("Simulation settings", 2000);
}

// Help menu handlers
void MainWindow::onUserGuide() {
    statusBar()->showMessage("Opening user guide...", 2000);
}

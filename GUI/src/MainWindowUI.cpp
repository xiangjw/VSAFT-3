#include "MainWindow.h"
#include "VTKView.h"
#include "BCManagerPanel.h"
#include "MaterialsPanel.h"
#include "ViewPanel.h"
#include "ResultsPanel.h"
#include "InfoPanel.h"
#include "LegendPanel.h"
#include "GridPanel.h"
#include "SettingsPanel.h"
#include "InitialConditionPanel.h"
#include "WellPanel.h"
#include "StressPanel.h"
#include "HardDataPanel.h"
#include "ControlPanel.h"
#include "ProjectManager.h"
#include "AboutDialog.h"
#include "version.h"
#include "WellVisualizer.h"

#include <QSplitter>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QActionGroup>
#include <QIcon>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include <QMessageBox>
#include <QScrollArea>
#include <QFrame>
// ============ Menu Creation ============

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
    
    separatorAct_ = fileMenu->addSeparator();
    for (int i = 0; i < MaxRecentFiles; ++i) {
        recentFileActs_[i] = new QAction(this);
        recentFileActs_[i]->setVisible(false);
        connect(recentFileActs_[i], &QAction::triggered, this, &MainWindow::onOpenRecentFile);
        fileMenu->addAction(recentFileActs_[i]);
    }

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

    const QIcon wellIcon(":/icons/well.png");
    auto actWell = editMenu->addAction(wellIcon, "&Well");
    actWell->setStatusTip("Edit wells");
    connect(actWell, &QAction::triggered, this, &MainWindow::onEditWell);

    const QIcon pumpIcon(":/icons/Pump.png");
    auto actPump = editMenu->addAction(pumpIcon, "&Pumping/Injection");
    actPump->setStatusTip("Edit pumping and injection");
    connect(actPump, &QAction::triggered, this, &MainWindow::onEditPump);

    const QIcon monitorIcon(":/icons/monitoring.png");
    auto actMonitor = editMenu->addAction(monitorIcon, "&Monitoring");
    actMonitor->setStatusTip("Edit monitoring points");
    connect(actMonitor, &QAction::triggered, this, &MainWindow::onEditMonitoring);

    const QIcon obsIcon(":/icons/Observation.png");
    auto actObs = editMenu->addAction(obsIcon, "&Observation");
    actObs->setStatusTip("Edit observation points");
    connect(actObs, &QAction::triggered, this, &MainWindow::onEditObservation);

    const QIcon hardIcon(":/icons/Hard.png");
    auto actHard = editMenu->addAction(hardIcon, "&Hard Data");
    actHard->setStatusTip("Edit hard data");
    connect(actHard, &QAction::triggered, this, &MainWindow::onEditHardData);

    const QIcon groupIcon(":/icons/Group.png");
    auto actGroup = editMenu->addAction(groupIcon, "&Group");
    actGroup->setStatusTip("Edit group definition");
    connect(actGroup, &QAction::triggered, this, &MainWindow::onEditGroup);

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
    viewDirectionMenu->addAction("&Top", this, [this] { onSetView(ViewDirection::Top); });
    viewDirectionMenu->addAction("&Bottom", this, [this] { onSetView(ViewDirection::Bottom); });
    viewDirectionMenu->addAction("&Front", this, [this] { onSetView(ViewDirection::Front); });
    viewDirectionMenu->addAction("B&ack", this, [this] { onSetView(ViewDirection::Back); });
    viewDirectionMenu->addAction("&Left", this, [this] { onSetView(ViewDirection::Left); });
    viewDirectionMenu->addAction("&Right", this, [this] { onSetView(ViewDirection::Right); });

    viewMenu->addSeparator();

    // Theme submenu
    auto themeMenu = viewMenu->addMenu("&Theme");

    actThemeDefault_ = themeMenu->addAction("&Default");
    actThemeDefault_->setCheckable(true);
    actThemeDefault_->setChecked(true);
    actThemeDefault_->setStatusTip("Apply default theme");
    connect(actThemeDefault_, &QAction::triggered, this, &MainWindow::onThemeDefault);

    actThemeDark_ = themeMenu->addAction("D&ark");
    actThemeDark_->setCheckable(true);
    actThemeDark_->setStatusTip("Apply dark theme");
    connect(actThemeDark_, &QAction::triggered, this, &MainWindow::onThemeDark);

    actThemeBlue_ = themeMenu->addAction("&Blue");
    actThemeBlue_->setCheckable(true);
    actThemeBlue_->setStatusTip("Apply blue theme");
    connect(actThemeBlue_, &QAction::triggered, this, &MainWindow::onThemeBlue);

    // Create action group for mutual exclusivity
    auto themeGroup = new QActionGroup(this);
    themeGroup->addAction(actThemeDefault_);
    themeGroup->addAction(actThemeDark_);
    themeGroup->addAction(actThemeBlue_);

    // --- Tools Menu ---
    auto toolsMenu = menuBar()->addMenu("&Tools");

    auto actNodePick = toolsMenu->addAction(QIcon(":/icons/node.png"), "&Node Picking");
    actNodePick->setStatusTip("Enable node picking mode");
    connect(actNodePick, &QAction::triggered, this, [this] {
        vtkView_->enableNodePicking();
        statusBar()->showMessage("Node picking (Shift=add, Ctrl=remove)");
    });

    auto actCellPick = toolsMenu->addAction(QIcon(":/icons/cell.png"), "&Cell Picking");
    actCellPick->setStatusTip("Enable cell picking mode");
    connect(actCellPick, &QAction::triggered, this, [this] {
        vtkView_->enableCellPicking();
        statusBar()->showMessage("Cell picking (Shift=add, Ctrl=remove)");
    });

    // --- Analysis Menu ---
    auto analysisMenu = menuBar()->addMenu("&Analysis");

    const QIcon runIcon(":/icons/Run.png");
    actRun_ = analysisMenu->addAction(runIcon, "&Run Simulation");
    actRun_->setStatusTip("Run groundwater flow simulation");
    actRun_->setEnabled(false);
    connect(actRun_, &QAction::triggered, this, &MainWindow::onRunSimulation);



    // --- Result Menu ---
    auto resultMenu = menuBar()->addMenu("R&esult");
    
    // Forward submenu
    auto forwardMenu = resultMenu->addMenu("&Forward");
    forwardMenu->addAction("&State Variable Process (FwdObs-Stress.dat)", this, &MainWindow::onStatePlot);
    
    auto contourMenu = forwardMenu->addMenu("&Contour");
    contourMenu->addAction("&Hydraulic Property Field", this, &MainWindow::onPropertyPlot);
    contourMenu->addAction("&State Variable Fields (Plot-Stress.dat)", this, &MainWindow::onStateContourPlot);
    
    // Inverse submenu
    auto inverseMenu = resultMenu->addMenu("&Inverse");
    
    auto estimateMenu = inverseMenu->addMenu("&Estimated Fields");
    estimateMenu->addAction("Saturated Hydraulic Conductivity (&Ks)", this, &MainWindow::onConductivityPlot);
    estimateMenu->addAction("Specific Storage (&Ss)", this, &MainWindow::onStoragePlot);
    estimateMenu->addAction("&Mean Field", this, &MainWindow::onMeanPlot);
    estimateMenu->addAction("&Others (estimate.dat)", this, &MainWindow::onOtherPlot);
    
    auto performanceMenu = inverseMenu->addMenu("&Performance");
    auto scatterMenu = performanceMenu->addMenu("Scatter &Plot");
    scatterMenu->addAction("&Head", this, &MainWindow::onHeadPlot);
    scatterMenu->addAction("&Drawdown", this, &MainWindow::onDrawdownPlot);
    scatterMenu->addAction("&Others (scatterplot.dat)", this, &MainWindow::onScatterPlot);
    performanceMenu->addAction("Iteration &Process", this, &MainWindow::onIterationPlot);

    // --- Help Menu ---
    auto helpMenu = menuBar()->addMenu("&Help");

    helpMenu->addAction("&Tecplot Directory...", this, &MainWindow::onTecplotDirectory);

    auto actUserGuide = helpMenu->addAction("&User Guide");
    actUserGuide->setStatusTip("Open user guide documentation");
    connect(actUserGuide, &QAction::triggered, this, &MainWindow::onUserGuide);

    helpMenu->addSeparator();

    auto actAbout = helpMenu->addAction("&About...");
    actAbout->setStatusTip("About this application");
    connect(actAbout, &QAction::triggered, this, [this] {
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

// ============ Toolbar Creation ============

void MainWindow::createToolbar() {
    auto toolbar = addToolBar("Main Toolbar");
    toolbar->setObjectName("MainToolBar");
    toolbar->setMovable(true);
    toolbar->setFloatable(true);

    // File actions
    auto actNew = toolbar->addAction(QIcon(":/icons/New.png"), "New");
    actNew->setToolTip("Create a new project");
    connect(actNew, &QAction::triggered, this, &MainWindow::onNewProject);

    auto actOpen = toolbar->addAction(QIcon(":/icons/Open.png"), "Open");
    actOpen->setToolTip("Open an existing project");
    connect(actOpen, &QAction::triggered, this, &MainWindow::onOpenProject);

    auto actSave = toolbar->addAction(QIcon(":/icons/Save.png"), "Save");
    actSave->setToolTip("Save current project");
    connect(actSave, &QAction::triggered, this, &MainWindow::onSaveProject);

    auto actSaveAs = toolbar->addAction(QIcon(":/icons/Saveas.png"), "Save As");
    actSaveAs->setToolTip("Save project under a new name");
    connect(actSaveAs, &QAction::triggered, this, &MainWindow::onSaveAsProject);

    toolbar->addSeparator();

    // Edit actions
    auto actBC = toolbar->addAction(QIcon(":/icons/Boundary.png"), "Boundary");
    actBC->setToolTip("Edit boundary conditions");
    connect(actBC, &QAction::triggered, this, &MainWindow::onEditBoundary);

    auto actWell = toolbar->addAction(QIcon(":/icons/well.png"), "Well");
    actWell->setToolTip("Edit well definitions");
    connect(actWell, &QAction::triggered, this, &MainWindow::onEditWell);

    auto actPump = toolbar->addAction(QIcon(":/icons/Pump.png"), "Pump");
    actPump->setToolTip("Edit pumping and injection rates");
    connect(actPump, &QAction::triggered, this, &MainWindow::onEditPump);

    auto actMonitor = toolbar->addAction(QIcon(":/icons/monitoring.png"), "Monitor");
    actMonitor->setToolTip("Edit monitoring point locations");
    connect(actMonitor, &QAction::triggered, this, &MainWindow::onEditMonitoring);

    auto actObs = toolbar->addAction(QIcon(":/icons/Observation.png"), "Observation");
    actObs->setToolTip("Edit observation point data");
    connect(actObs, &QAction::triggered, this, &MainWindow::onEditObservation);

    auto actHard = toolbar->addAction(QIcon(":/icons/Hard.png"), "Hard Data");
    actHard->setToolTip("Edit hard data (field measurements)");
    connect(actHard, &QAction::triggered, this, &MainWindow::onEditHardData);

    auto actGroup = toolbar->addAction(QIcon(":/icons/Group.png"), "Group");
    actGroup->setToolTip("Edit group definitions");
    connect(actGroup, &QAction::triggered, this, &MainWindow::onEditGroup);

    toolbar->addSeparator();

    // Standard edit actions
    auto actCut = toolbar->addAction(QIcon(":/icons/Cut.png"), "Cut");
    actCut->setToolTip("Cut selected content to clipboard");
    
    auto actCopy = toolbar->addAction(QIcon(":/icons/Copy.png"), "Copy");
    actCopy->setToolTip("Copy selected content to clipboard");
    
    auto actPaste = toolbar->addAction(QIcon(":/icons/Paste.png"), "Paste");
    actPaste->setToolTip("Paste content from clipboard");

    toolbar->addSeparator();

    // Run action
    actRun_ = toolbar->addAction(QIcon(":/icons/Run.png"), "Run Simulation");
    actRun_->setStatusTip("Run SLE3D simulation");
    actRun_->setEnabled(false);  // Enable when project is loaded
    connect(actRun_, &QAction::triggered, this, &MainWindow::onRunSimulation);

    toolbar->addSeparator();

    // About action
    auto actAbout = toolbar->addAction(QIcon(":/icons/about.png"), "About");
    actAbout->setToolTip("About VSAFT3 application");
    connect(actAbout, &QAction::triggered, this, [this] {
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

// ============ Status Bar Creation ============

void MainWindow::createStatusBar() {
    statusBar()->showMessage("Ready");
}

// ============ Layout Creation ============

void MainWindow::createLayout() {
    // Create central splitter
    auto splitter = new QSplitter(Qt::Horizontal, this);

    // ========== LEFT PANEL: Three Main Tabs (General, Setting, Control) ==========
    auto leftTabs = new QTabWidget(splitter);
    leftTabs->setMaximumWidth(350);
    leftTabs->setMinimumWidth(280);

    // ========== TAB 1: GENERAL ==========
    // Contains: Grid, Problem Definition, Simulation Control, Time Steps
    auto generalWidget = new QWidget(leftTabs);
    auto generalLayout = new QVBoxLayout(generalWidget);
    generalLayout->setContentsMargins(0, 0, 0, 0);
    generalLayout->setSpacing(5);
    
    // Grid panel
    gridPanel_ = new GridPanel(generalWidget);
    generalLayout->addWidget(gridPanel_);
    
    // Settings panel (Problem Definition, Simulation Control, Time Steps, Transport Properties)
    settingsPanel_ = new SettingsPanel(generalWidget);
    generalLayout->addWidget(settingsPanel_);
    
    generalLayout->addStretch();

    // ========== TAB 2: SETTING (NO SUB-TABS - Direct scrollable layout) ==========
    auto settingWidget = new QWidget(leftTabs);
    auto settingLayout = new QVBoxLayout(settingWidget);
    settingLayout->setContentsMargins(0, 0, 0, 0);  // Changed from (5, 5, 5, 5)
    settingLayout->setSpacing(0);  // Changed from 10
    
    // Create scroll area for all setting panels
    auto settingScrollArea = new QScrollArea(settingWidget);
    settingScrollArea->setWidgetResizable(true);
    settingScrollArea->setFrameShape(QFrame::NoFrame);
    settingScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);  // ADDED: Disable horizontal scroll
    settingScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);     // ADDED: Only show vertical when needed
    
    auto settingContentWidget = new QWidget();
    auto settingContentLayout = new QVBoxLayout(settingContentWidget);
    settingContentLayout->setSpacing(5);  // Changed from 10
    settingContentLayout->setContentsMargins(5, 5, 5, 5);
    
    // Add all panels directly (no tabs)
    materialsPanel_ = new MaterialsPanel(&materialDefs_, settingContentWidget);
    materialsPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);  // ADDED
    settingContentLayout->addWidget(materialsPanel_);
    
    bcPanel_ = new BCManagerPanel(settingContentWidget);
    bcPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);  // ADDED
    settingContentLayout->addWidget(bcPanel_);
    
    initialConditionPanel_ = new InitialConditionPanel(settingContentWidget);
    initialConditionPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);  // ADDED
    settingContentLayout->addWidget(initialConditionPanel_);
    
    hardDataPanel_ = new HardDataPanel(settingContentWidget);
    hardDataPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);  // ADDED
    settingContentLayout->addWidget(hardDataPanel_);
    
    settingContentLayout->addStretch();
    
    settingScrollArea->setWidget(settingContentWidget);
    settingLayout->addWidget(settingScrollArea);

    // ========== TAB 3: CONTROL ==========
    // Contains: Output Control, SLE Control, Advanced Options
    auto controlWidget = new QWidget(leftTabs);
    auto controlLayout = new QVBoxLayout(controlWidget);
    controlLayout->setContentsMargins(5, 5, 5, 5);
    controlLayout->setSpacing(10);
    
    controlPanel_ = new ControlPanel(controlWidget);
    controlLayout->addWidget(controlPanel_);
    controlLayout->addStretch();

    // Add three main tabs
    leftTabs->addTab(generalWidget, "General");
    leftTabs->addTab(settingWidget, "Setting");
    leftTabs->addTab(controlWidget, "Control");

    // ========== CENTER: VTK View ==========
    vtkView_ = new VTKView(&materialDefs_, splitter);

    // ========== RIGHT SIDE: View Controls + Legends + Info ==========
    auto rightWidget = new QWidget(splitter);
    auto rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(5, 5, 5, 5);
    rightLayout->setSpacing(5);

    // View Controls Section
    viewPanel_ = new ViewPanel(rightWidget);
    rightLayout->addWidget(viewPanel_);

    // Material Assignment Section (quick assign)
    auto materialAssignGroup = new QGroupBox("Assign Material", rightWidget);
    auto materialAssignLayout = new QVBoxLayout(materialAssignGroup);
    
    auto materialLabel = new QLabel("Select material then click cells:", rightWidget);
    materialLabel->setStyleSheet("QLabel { font-size: 8pt; color: #666; }");
    materialAssignLayout->addWidget(materialLabel);
    
    materialCombo_ = new QComboBox(rightWidget);
    materialCombo_->setToolTip("Choose material to assign");
    materialAssignLayout->addWidget(materialCombo_);
    
    auto btnAssignMat = new QPushButton("Assign to Selected", rightWidget);
    btnAssignMat->setToolTip("Apply material to selected cells");
    connect(btnAssignMat, &QPushButton::clicked, this, [this]() {
        int materialId = materialCombo_->currentData().toInt();
        
        if (applyToAllLayers_) {
            // Get min/max layers from ViewPanel
            int minLayer = viewPanel_->getMinLayer();
            int maxLayer = viewPanel_->getMaxLayer();
            
            vtkView_->onAssignMaterialToSelectionAllLayers(materialId, minLayer, maxLayer);
            statusBar()->showMessage(
                QString("Assigned material to layers %1-%2").arg(minLayer).arg(maxLayer), 
                3000);
        } else {
            vtkView_->onAssignMaterialToSelection(materialId);
            statusBar()->showMessage("Assigned material to selected cells", 2000);
        }
    });
    materialAssignLayout->addWidget(btnAssignMat);
    
    rightLayout->addWidget(materialAssignGroup);

    // BC Assignment Section (quick assign)
    auto bcAssignGroup = new QGroupBox("Assign BC", rightWidget);
    auto bcAssignLayout = new QVBoxLayout(bcAssignGroup);
    
    bcCombo_ = new QComboBox(rightWidget);
    bcCombo_->addItem("(Remove BC)", QVariant(-1));  // FIXED: Wrap in QVariant
    bcCombo_->insertSeparator(1);
    bcCombo_->setToolTip("Choose boundary condition to assign or remove");
    bcAssignLayout->addWidget(bcCombo_);
    
    auto btnAssignBC = new QPushButton("Assign to Selected", rightWidget);
    btnAssignBC->setToolTip("Apply BC to selected faces (or remove if '(Remove BC)' selected)");
    connect(btnAssignBC, &QPushButton::clicked, this, [this]() {
        int bcId = bcCombo_->currentData().toInt();
        
        if (bcId == -1) {
            // Remove BC from selected faces
            vtkView_->onRemoveBCFromSelection();
            statusBar()->showMessage("Removed BC from selected faces", 2000);
        } else {
            // Assign BC to selected faces
            vtkView_->onAssignBCToSelection(bcId);
            statusBar()->showMessage("Assigned BC to selected faces", 2000);
        }
    });
    bcAssignLayout->addWidget(btnAssignBC);
    
    rightLayout->addWidget(bcAssignGroup);

    // Legends
    legendPanel_ = new LegendPanel(rightWidget);
    rightLayout->addWidget(legendPanel_);
    
    // Info Panel
    infoPanel_ = new InfoPanel(rightWidget);
    auto infoGroup = new QGroupBox("Cell Info", rightWidget);
    auto infoGroupLayout = new QVBoxLayout(infoGroup);
    infoGroupLayout->setContentsMargins(5, 5, 5, 5);
    infoGroupLayout->addWidget(infoPanel_);
    rightLayout->addWidget(infoGroup);
    
    rightLayout->addStretch();
    
    rightWidget->setMaximumWidth(300);
    rightWidget->setMinimumWidth(250);

    // Add to splitter
    splitter->addWidget(leftTabs);
    splitter->addWidget(vtkView_);
    splitter->addWidget(rightWidget);

    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setStretchFactor(2, 0);
    
    QList<int> sizes;
    sizes << 300 << 1400 << 280;
    splitter->setSizes(sizes);

    setCentralWidget(splitter);

    // Connect ViewPanel signals
    connect(viewPanel_, &ViewPanel::signalDefaultView, this, [this]() {
        vtkView_->resetCamera();
        vtkView_->setView(ViewDirection::Top);
        viewPanel_->setViewDirection(ViewDirection::Top);  // Update combo box
        statusBar()->showMessage("Default view: Zoom extent, view from top", 2000);
    });
    
    connect(viewPanel_, &ViewPanel::signalSetView, this, [this](ViewDirection dir) {
        vtkView_->setView(dir);
        const char* viewNames[] = {"Top", "Bottom", "Front", "Back", "Left", "Right"};
        statusBar()->showMessage(QString("View set to: %1").arg(viewNames[static_cast<int>(dir)]), 2000);
    });
    
    connect(viewPanel_, &ViewPanel::signalEnableNodePicking, vtkView_, &VTKView::enableNodePicking);
    connect(viewPanel_, &ViewPanel::signalEnableCellPicking, vtkView_, &VTKView::enableCellPicking);
    connect(viewPanel_, &ViewPanel::signalClearSelection, vtkView_, &VTKView::onClearCellSelection);
    connect(viewPanel_, &ViewPanel::signalToggleCellBoundaries, vtkView_, &VTKView::onToggleCellBoundaries);
    

    // Initialize combos
    legendPanel_->setMaterials(materialDefs_);

// Material combo - INCLUDE "Not Used" material (ID 0) for un-assignment
materialCombo_->addItem("Not Used", QVariant(0));  // FIXED: Wrap in QVariant
materialCombo_->insertSeparator(1);

for (const auto& mat : materialDefs_) {
    materialCombo_->addItem(mat.name, QVariant(static_cast<int>(mat.id)));  // FIXED
}

// BC combo
bcCombo_->addItem("(Remove BC)", QVariant(-1));  // FIXED: Wrap in QVariant
bcCombo_->insertSeparator(1);

// Update material combo when materials change
connect(materialsPanel_, &MaterialsPanel::signalMaterialsModified, this, [this]() {
    legendPanel_->setMaterials(materialDefs_);
    vtkView_->onMaterialsModified();
    
    materialCombo_->clear();
    materialCombo_->addItem("Not Used", QVariant(0));  // FIXED
    materialCombo_->insertSeparator(1);
    
    for (const auto& mat : materialDefs_) {
        materialCombo_->addItem(mat.name, QVariant(static_cast<int>(mat.id)));  // FIXED
    }
    
    auto& materialData = Module::ProjectManager::instance().materialData();
    auto cellAssignments = materialData.getAllCellAssignments();
    materialsPanel_->updateMaterialUsage(cellAssignments);
});

    // Grid panel connections
    connect(gridPanel_, &GridPanel::signalCreateGrid, this, [this](int nx, int ny, int nz, double dx, double dy, double dz) {
        bool success = Module::ProjectManager::instance().createNewGrid(nx, ny, nz, dx, dy, dz);
        
        if (success) {
            vtkView_->buildGrid(nx, ny, nz, dx, dy, dz);
            legendPanel_->setMaterials(materialDefs_);
            actSave_->setEnabled(true);
            actSaveAs_->setEnabled(true);
            actRun_->setEnabled(true);
            statusBar()->showMessage("Grid created");
        } else {
            QMessageBox::warning(this, "Error", "Failed to create grid");
        }
    });

    connect(gridPanel_, &GridPanel::signalRefineLayer, this, 
        [this](char dir, int layer, int level) {
            bool success = Module::ProjectManager::instance()
                .refineGridCells(dir, layer, layer, static_cast<unsigned char>(level));
            
            if (success) {
                vtkView_->updateGrid();
                legendPanel_->setMaterials(materialDefs_);
                statusBar()->showMessage(
                    QString("Refined %1-direction layer %2 (level %3). Materials preserved.")
                    .arg(dir).arg(layer).arg(level), 5000);
                gridPanel_->updateGridInfo();
            } else {
                QMessageBox::warning(this, "Refinement Failed",
                    QString("Could not apply grid refinement to %1-direction layer %2.")
                    .arg(dir).arg(layer));
            }
        });

    // VTK view hover signal
    connect(vtkView_, &VTKView::signalCellHovered, this, 
        [this](long cellId, double x, double y, double z) {
            if (cellId >= 0) {
                auto& materialData = Module::ProjectManager::instance().materialData();
                int materialId = materialData.getMaterialForCell(cellId);
                
                QString materialName;
                if (materialId == 0) {
                    materialName = "Not Used";  // Special case
                } else {
                    materialName = "Unknown";
                    for (const auto& mat : materialDefs_) {
                        if (mat.id == materialId) {
                            materialName = mat.name;
                            break;
                        }
                    }
                }
                
                auto& gridData = Module::ProjectManager::instance().gridData();
                int nx = gridData.nx();
                int ny = gridData.ny();
                
                int k = cellId / (nx * ny);
                int j = (cellId % (nx * ny)) / nx;
                int i = cellId % nx;
                
                QString info = QString(
                    "<b>Cell Information</b><br>"
                    "Cell ID: %1<br>"
                    "IJK: (%2, %3, %4)<br>"
                    "Position: (%.3f, %.3f, %.3f)<br>"
                    "Material: %5")
                    .arg(cellId)
                    .arg(i).arg(j).arg(k)
                    .arg(x, 0, 'f', 3).arg(y, 0, 'f', 3).arg(z, 0, 'f', 3)
                    .arg(materialName);
                
                infoPanel_->setInfo(info);
            } else {
                infoPanel_->clearInfo();
            }
        });

    // Well panel connections
    connect(wellPanel_, &WellPanel::signalWellsChanged, this, [this]() {
        vtkView_->onWellsModified();
        
        // Update legend with all 4 well types
        auto& wellVisualizer = vtkView_->getWellVisualizer();
        viewPanel_->updateWellLegend(
            wellVisualizer.getNotAssignedCount(),
            wellVisualizer.getPumpingCount(),
            wellVisualizer.getMonitoringCount(),
            wellVisualizer.getBothCount()
        );
    });

    // In createLayout(), connect the apply to all layers signal:
    connect(viewPanel_, &ViewPanel::signalApplyToAllLayersChanged, this, 
        [this](bool enabled) {
            applyToAllLayers_ = enabled;
            statusBar()->showMessage(
                enabled ? "Material assignment will apply to all visible layers" 
                        : "Material assignment only to selected cells", 
                2000);
        });
}
#include "MainWindow.h"
#include "VTKView.h"
#include "BCManagerPanel.h"
#include "MaterialsPanel.h"
#include "ViewPanel.h"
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

  // NEW: Save/Load View actions
  auto actSaveView = viewMenu->addAction(QIcon(":/icons/Save.png"), "Sa&ve View...");
  actSaveView->setShortcut(QKeySequence("Ctrl+Shift+S"));
  actSaveView->setStatusTip("Save current view settings");
  connect(actSaveView, &QAction::triggered, this, &MainWindow::onSaveView);

  auto actLoadView = viewMenu->addAction(QIcon(":/icons/Open.png"), "&Load View...");
  actLoadView->setShortcut(QKeySequence("Ctrl+Shift+O"));
  actLoadView->setStatusTip("Load saved view settings");
  connect(actLoadView, &QAction::triggered, this, &MainWindow::onLoadView);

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
    if (viewPanel_) {
      viewPanel_->setPickingMode(SelectionMode::Node);
    }
  });

  auto actCellPick = toolsMenu->addAction(QIcon(":/icons/cell.png"), "&Cell Picking");
  actCellPick->setStatusTip("Enable cell picking mode");
  connect(actCellPick, &QAction::triggered, this, [this] {
    if (viewPanel_) {
      viewPanel_->setPickingMode(SelectionMode::Cell);
    }
  });

  auto actPolygonSelect = toolsMenu->addAction(QIcon(":/icons/polygon.png"), "&Polygon Selection");
  actPolygonSelect->setStatusTip("Draw polygon to select multiple cells/nodes");
  connect(actPolygonSelect, &QAction::triggered, this, [this] {
    if (viewPanel_) {
      viewPanel_->setPickingMode(SelectionMode::Polygon);
    }
  });

  toolsMenu->addSeparator();

  auto actClearSelection = toolsMenu->addAction(QIcon(":/icons/clear.png"), "Clear &Selection");
  actClearSelection->setStatusTip("Clear all selected entities");
  actClearSelection->setShortcut(QKeySequence("Esc"));
  connect(actClearSelection, &QAction::triggered, this, [this] {
    if (viewPanel_) {
      viewPanel_->clearSelection();
    }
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
  actRun_->setEnabled(false); // Enable when project is loaded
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

  // Get reference to ProjectManager's materials ONCE at the top
  auto& materialData = Module::ProjectManager::instance().materialData();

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
  connect(gridPanel_, &GridPanel::signalCreateGrid, this, &MainWindow::createUniformGrid);

  connect(gridPanel_, &GridPanel::signalUpdateSpacing, this,
          [this](char direction, const std::vector<double>& spacing) {
            auto& gridData = Module::ProjectManager::instance().gridData();

            // Update spacing in the model
            if (direction == 'X') {
              gridData.setXSpacing(spacing);
            } else if (direction == 'Y') {
              gridData.setYSpacing(spacing);
            } else if (direction == 'Z') {
              gridData.setZSpacing(spacing);
            }

            // Refresh the visualization
            vtkView_->updateGrid();
            setDirty(true);
          });

  connect(gridPanel_, &GridPanel::signalRefineLayer, this, [this](char direction, int layer, unsigned char level) {
    auto& gridData = Module::ProjectManager::instance().gridData();

    // Apply refinement to a single layer
    gridData.refineCellsInDirection(direction, layer, layer, level);

    // Refresh the visualization
    vtkView_->updateGrid();
    if (viewPanel_) {
      auto& gridData = Module::ProjectManager::instance().gridData();
      viewPanel_->updateLayerRange(gridData.nz());
    }
    if (initialConditionPanel_) {
      initialConditionPanel_->onGridChanged();
    }
    statusBar()->showMessage(QString("Grid loaded: %1x%2x%3").arg(gridData.nx()).arg(gridData.ny()).arg(gridData.nz()),
                             3000);
    setDirty(true);
  });
  // Settings panel (Problem Definition, Simulation Control, Time Steps, Transport Properties)
  settingsPanel_ = new SettingsPanel(generalWidget);
  generalLayout->addWidget(settingsPanel_);

  generalLayout->addStretch();

  // ========== TAB 2: SETTING (NO SUB-TABS - Direct scrollable layout) ==========
  auto settingWidget = new QWidget(leftTabs);
  auto settingLayout = new QVBoxLayout(settingWidget);
  settingLayout->setContentsMargins(0, 0, 0, 0);
  settingLayout->setSpacing(0);

  // Create scroll area for all setting panels
  auto settingScrollArea = new QScrollArea(settingWidget);
  settingScrollArea->setWidgetResizable(true);
  settingScrollArea->setFrameShape(QFrame::NoFrame);
  settingScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  settingScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

  auto settingContentWidget = new QWidget();
  auto settingContentLayout = new QVBoxLayout(settingContentWidget);
  settingContentLayout->setSpacing(5);
  settingContentLayout->setContentsMargins(5, 5, 5, 5);

  // FIXED: Store the materials vector pointer properly
  // Get the address of the vector inside MaterialData
  materialsPanel_ = new MaterialsPanel(settingContentWidget);  // No materials parameter

  materialsPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  settingContentLayout->addWidget(materialsPanel_);
  materialsPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  settingContentLayout->addWidget(materialsPanel_);

  bcPanel_ = new BCManagerPanel(settingContentWidget);
  bcPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  settingContentLayout->addWidget(bcPanel_);

  initialConditionPanel_ = new InitialConditionPanel(settingContentWidget);
  initialConditionPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  settingContentLayout->addWidget(initialConditionPanel_);

  hardDataPanel_ = new HardDataPanel(settingContentWidget);
  hardDataPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  settingContentLayout->addWidget(hardDataPanel_);
  // Connect settings changes to update hard data panel visibility
  connect(settingsPanel_, &SettingsPanel::signalSettingsChanged, hardDataPanel_, &HardDataPanel::updateVisibility);

  // Initial visibility check
  hardDataPanel_->updateVisibility();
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
  //ADD THIS: Connect ControlPanel signal to MainWindow slot
  connect(controlPanel_, &ControlPanel::signalCurrentStressChanged, this, &MainWindow::onCurrentStressChanged);
  // Add three main tabs
  leftTabs->addTab(generalWidget, "General");
  leftTabs->addTab(settingWidget, "Setting");
  leftTabs->addTab(controlWidget, "Control");

  // ========== CENTER: VTK View - FIXED: Use ProjectManager's materials ==========
  vtkView_ = new VTKView(&materialData.getAllMaterials(), splitter);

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
  bcCombo_->addItem("(Remove BC)", -1);
  bcCombo_->insertSeparator(1);
  bcCombo_->setToolTip("Choose boundary condition to assign or remove");
  bcAssignLayout->addWidget(bcCombo_);
  updateBCComboBox();
  auto btnAssignBC = new QPushButton("Assign to Selected", rightWidget);
  btnAssignBC->setToolTip("Apply BC to selected boundary nodes (or remove if '(Remove BC)' selected)");
  connect(btnAssignBC, &QPushButton::clicked, this, [this]() {
    int bcId = bcCombo_->currentData().toInt();

    // Check if there's an active stress
    auto& stressData = Module::ProjectManager::instance().stressData();
    if (!stressData.getCurrentStress()) {
      QMessageBox::warning(this, "No Active Stress",
                           "Please create and activate a stress period before assigning boundary conditions.\n\n"
                           "Go to: Stress Panel → Add Stress");
      return;
    }

    if (applyToAllLayers_) {
      // ✅ FIX: Apply to ALL layers (1 to max), not just visible layers
      // The selected node's layer will determine which relative position to propagate
      auto& gridData = Module::ProjectManager::instance().gridData();

      // Determine max layers based on current view direction
      ViewDirection currentView = vtkView_->getCurrentViewDirection();
      int maxLayers = 0;

      switch (currentView) {
        case ViewDirection::Top:
        case ViewDirection::Bottom:
          maxLayers = gridData.nz(); // Z-layers (cells)
          break;
        case ViewDirection::Front:
        case ViewDirection::Back:
          maxLayers = gridData.ny(); // Y-layers (cells)
          break;
        case ViewDirection::Left:
        case ViewDirection::Right:
          maxLayers = gridData.nx(); // X-layers (cells)
          break;
      }

      // ✅ Propagate through ALL layers (from 1 to maxLayers)
      int minLayer = 1;
      int maxLayer = maxLayers;

      if (bcId == -1) {
        vtkView_->onRemoveBCFromSelectionAllLayers(minLayer, maxLayer);
        statusBar()->showMessage(QString("Removed BC from all layers (1-%1)").arg(maxLayer), 3000);
      } else {
        vtkView_->onAssignBCToSelectionAllLayers(bcId, minLayer, maxLayer);
        statusBar()->showMessage(QString("BC assigned to all layers (1-%1) at selected node positions").arg(maxLayer),
                                 3000);
      }
    } else {
      // Apply only to selected nodes
      if (bcId == -1) {
        vtkView_->onRemoveBCFromSelection();
        statusBar()->showMessage("Removed BC from selected nodes", 2000);
      } else {
        vtkView_->onAssignBCToSelection(bcId);
        statusBar()->showMessage("BC assigned to boundary nodes only (surface + material interfaces)", 3000);
      }
    }
  });
  bcAssignLayout->addWidget(btnAssignBC);

  rightLayout->addWidget(bcAssignGroup);

  // Legends - ADD STRETCH FACTOR OF 1 TO EXPAND
  legendPanel_ = new LegendPanel(rightWidget);
  rightLayout->addWidget(legendPanel_, 1); // CHANGED: Added stretch factor 1
  // ✅ ADD LegendPanel → VTKView connections HERE (moved from createConnections)
  connect(legendPanel_, &LegendPanel::materialVisibilityChanged, vtkView_, &VTKView::setMaterialVisible);
  connect(legendPanel_, &LegendPanel::boundaryVisibilityChanged, vtkView_, &VTKView::setBoundaryConditionVisible);
  connect(legendPanel_, &LegendPanel::wellVisibilityChanged, vtkView_, &VTKView::setWellVisible);
  connect(legendPanel_, &LegendPanel::wellTypeVisibilityChanged, vtkView_, &VTKView::setWellTypeVisible);
  // Info Panel - REMOVE the stretch, keep at bottom
  infoPanel_ = new InfoPanel(rightWidget);
  auto infoGroup = new QGroupBox("Info", rightWidget);
  auto infoGroupLayout = new QVBoxLayout(infoGroup);
  infoGroupLayout->setContentsMargins(5, 5, 5, 5);
  infoGroupLayout->addWidget(infoPanel_);
  rightLayout->addWidget(infoGroup); // CHANGED: No stretch factor (stays at bottom)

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

  // Connect VTKView signals to InfoPanel - FIXED FORMAT SPECIFIERS
  connect(vtkView_, &VTKView::signalCellHovered, this, [this](long cellId, double x, double y, double z) {
    if (cellId < 0) {
      infoPanel_->clearInfo();
    } else {
      // Get material info for the cell
      auto& materialData = Module::ProjectManager::instance().materialData();
      int materialId = materialData.getCellMaterialId(cellId);

      QString materialName = "Not Assigned";
      if (materialId == 0) {
        materialName = "Not_Used";
      } else {
        const Model::MaterialDefinition* mat = materialData.getMaterial(materialId);
        if (mat) {
          materialName = QString::fromStdString(mat->name());
        } else {
          materialName = QString("ID %1 (Not Found)").arg(materialId);
        }
      }

      QString html = QString(
              "<b>Cell ID:</b> %1<br>"
              "<b>Position:</b> (%2, %3, %4)<br>"
              "<b>Material:</b> %5"
              ).arg(cellId)
               .arg(x, 0, 'f', 2)
               .arg(y, 0, 'f', 2)
               .arg(z, 0, 'f', 2)
               .arg(materialName);

      infoPanel_->setInfo(html);
    }
  });

  // NEW: BC node hover
  connect(vtkView_, &VTKView::signalNodeHovered, this,
          [this](vtkIdType nodeId, [[maybe_unused]] int bcId, const QString& bcType, double x, double y, double z) {
            QString html = QString(
                               "<b>BC Node:</b> %1<br>"
                               "<b>Position:</b> (%2, %3, %4)<br>"
                               "<b>BC Type:</b> %5")
                           .arg(nodeId)
                           .arg(x, 0, 'f', 2)
                           .arg(y, 0, 'f', 2)
                           .arg(z, 0, 'f', 2)
                           .arg(bcType);

            infoPanel_->setInfo(html);
          });

  // NEW: Well hover
  connect(vtkView_, &VTKView::signalWellHovered, this,
          [this]([[maybe_unused]] int wellId, const QString& wellName, const QString& wellType, double x, double y,
                 double z) {
            QString html = QString(
                               "<b>Well:</b> %1<br>"
                               "<b>Type:</b> %2<br>"
                               "<b>Coordinates:</b> (%3, %4, %5)")
                           .arg(wellName)
                           .arg(wellType)
                           .arg(x, 0, 'f', 2)
                           .arg(y, 0, 'f', 2)
                           .arg(z, 0, 'f', 2);

            infoPanel_->setInfo(html);
          });

  connect(vtkView_, &VTKView::signalCellPicked, this, [this](long cellId, double x, double y, double z) {
    // Get material info for the cell
    auto& materialData = Module::ProjectManager::instance().materialData();
    int materialId = materialData.getCellMaterialId(cellId);

    QString materialName = "Not Assigned";
    if (materialId == 0) {
      materialName = "Not_Used";
    } else {
      const Model::MaterialDefinition* mat = materialData.getMaterial(materialId);
      if (mat) {
        materialName = QString::fromStdString(mat->name());
      } else {
        materialName = QString("ID %1 (Not Found)").arg(materialId);
      }
    }

    // FIXED: Use %1, %2, %3, %4, %5 instead of %.2f
    QString html = QString(
            "<b>Selected Cell ID:</b> %1<br>"
            "<b>Position:</b> (%2, %3, %4)<br>"
            "<b>Material:</b> %5"
            ).arg(cellId)
             .arg(x, 0, 'f', 2)
             .arg(y, 0, 'f', 2)
             .arg(z, 0, 'f', 2)
             .arg(materialName);

    infoPanel_->setInfo(html);
  });

  // Connect ViewPanel signals
  connect(viewPanel_, &ViewPanel::signalDefaultView, this, [this]() {
    vtkView_->resetCamera();
    vtkView_->setView(ViewDirection::Top);
    viewPanel_->setViewDirection(ViewDirection::Top);
    statusBar()->showMessage("Default view: Zoom extent, view from top", 2000);
  });

  connect(viewPanel_, &ViewPanel::signalSetView, this, [this](ViewDirection dir) {
    vtkView_->setView(dir);

    // Update layer range max based on view direction
    auto& gridData = Module::ProjectManager::instance().gridData();
    int maxLayers = 0;
    switch (dir) {
      case ViewDirection::Top:
      case ViewDirection::Bottom:
        maxLayers = gridData.nz();
        break;
      case ViewDirection::Front:
      case ViewDirection::Back:
        maxLayers = gridData.ny();
        break;
      case ViewDirection::Left:
      case ViewDirection::Right:
        maxLayers = gridData.nx();
        break;
    }

    viewPanel_->updateLayerRange(maxLayers);

    const char* viewNames[] = {"Top", "Bottom", "Front", "Back", "Left", "Right"};
    statusBar()->showMessage(QString("View set to: %1").arg(viewNames[static_cast<int>(dir)]), 2000);
  });

  // Connect layer range changes
  connect(viewPanel_, &ViewPanel::signalLayerRangeChanged, this, [this](int minLayer, int maxLayer) {
    vtkView_->setVisibleLayerRange(minLayer, maxLayer);
    statusBar()->showMessage(QString("Visible layers: %1 to %2").arg(minLayer).arg(maxLayer), 2000);
  });

  // Connect apply to all layers toggle
  connect(viewPanel_, &ViewPanel::signalApplyToAllLayersChanged, this,
          [this](bool enabled) {
            applyToAllLayers_ = enabled;
            statusBar()->showMessage(
                enabled
                  ? "Material assignment will apply to all visible layers"
                  : "Material assignment only to selected cells",
                2000);
          });

  // Connect ViewPanel display signals to VTKView
  if (viewPanel_ && vtkView_) {
    connect(viewPanel_, &ViewPanel::signalToggleCellBoundaries,
            vtkView_, &VTKView::onToggleCellBoundaries);

    // Selection mode connections
    connect(viewPanel_, &ViewPanel::signalEnableCellPicking, this, [this]() {
      vtkView_->enableCellPicking();
      statusBar()->showMessage("Cell picking enabled (Shift=add, Ctrl=remove)", 2000);
    });

    connect(viewPanel_, &ViewPanel::signalEnableNodePicking, this, [this]() {
      vtkView_->enableNodePicking();
    });

    connect(viewPanel_, &ViewPanel::signalEnablePolygonSelection, this, [this]() {
      vtkView_->enablePolygonSelection();
    });

    connect(viewPanel_, &ViewPanel::signalDisablePickingMode, this, [this]() {
      vtkView_->disablePickingMode();
    });

    connect(viewPanel_, &ViewPanel::signalClearSelection, this, [this]() {
      vtkView_->onClearCellSelection();
    });
  }

  // ✅ NEW: Connect to MaterialData signals instead of panel signals

  // 1. Material definitions changed (add/remove/update properties/color/name)
  connect(&materialData, &Model::MaterialData::materialsChanged, this, [this]() {
    auto& matData = Module::ProjectManager::instance().materialData();
    const auto& materials = matData.getAllMaterials();

    // Update materials panel table
    materialsPanel_->updateMaterialsList();

    // Update legend with new colors/names
    legendPanel_->setMaterials(materials);

    // Update VTK view colors
    vtkView_->onMaterialsModified();

    // Update material combo box
    materialCombo_->clear();
    for (const auto& mat : materials) {
      materialCombo_->addItem(QString::fromStdString(mat.name()), mat.id());
    }

    // Mark project dirty
    setDirty(true);

    statusBar()->showMessage("Materials updated", 2000);
  });

  // 2. Cell assignments changed (cells assigned to materials)
  connect(&materialData, &Model::MaterialData::materialAssignmentsChanged, this, [this]() {
    auto& matData = Module::ProjectManager::instance().materialData();

    // Update usage counts in materials panel
    auto cellAssignments = matData.getAllCellAssignments();
    materialsPanel_->updateMaterialUsage(cellAssignments);

    // Mark project dirty
    setDirty(true);

    // DON'T update legend/VTK colors - they haven't changed
    statusBar()->showMessage("Material assignments updated", 2000);
  });
  // 2. Cell assignments changed (cells assigned to materials)
  connect(&materialData, &Model::MaterialData::materialAssignmentsChanged, this, [this]() {
    auto& matData = Module::ProjectManager::instance().materialData();

    // Update usage counts in materials panel
    auto cellAssignments = matData.getAllCellAssignments();
    materialsPanel_->updateMaterialUsage(cellAssignments);

    // Mark project dirty
    setDirty(true);

    // DON'T update legend/VTK colors - they haven't changed
    statusBar()->showMessage("Material assignments updated", 2000);
  });
  
  // Connect legend color changes to Module API
  connect(legendPanel_, &LegendPanel::materialColorChanged, this, [this](int materialId, QColor color) {
    auto& materialData = Module::ProjectManager::instance().materialData();

    // ✅ Get material, update it, and use Module API
    Model::MaterialDefinition* mat = materialData.getMaterial(materialId);
    if (mat) {
      Model::MaterialDefinition updated = *mat;
      updated.setColor(color);

      // ✅ Use Module API - this will emit materialsChanged()
      materialData.updateMaterial(materialId, updated);

  
    }
  });

  // Add to ViewPanel signal connections
  connect(viewPanel_, &ViewPanel::signalEnablePolygonSelection, this, [this]() {
    vtkView_->enablePolygonSelection();
    statusBar()->showMessage("Polygon selection enabled", 2000); // ← CHANGED
  });

  //ADD: Connect node picking signal to InfoPanel
  connect(vtkView_, &VTKView::signalNodePicked, this, [this](vtkIdType nodeId, double x, double y, double z) {
    QString html = QString(
            "<b>Selected Node ID:</b> %1<br>"
            "<b>Position:</b> (%2, %3, %4)"
            ).arg(nodeId)
             .arg(x, 0, 'f', 2)
             .arg(y, 0, 'f', 2)
             .arg(z, 0, 'f', 2);

    infoPanel_->setInfo(html);
    statusBar()->showMessage(QString("Node %1 selected").arg(nodeId), 2000);
  });

  // ✅ Connect to BoundaryConditionData signals
  auto& bcData = Module::ProjectManager::instance().bcData();

  // 1. BC definitions changed (add/remove/update)
  connect(&bcData, &Model::BoundaryConditionData::bcsChanged, this, [this]() {
    auto& bcData = Module::ProjectManager::instance().bcData();
    
    // Update BC panel list
    if (bcPanel_) {
      bcPanel_->refreshBCList();
    }
    
    // Update legend
    if (legendPanel_) {
      legendPanel_->setBoundaryConditions(bcData.getAllBCs());
    }
    
    // Update BC combo box
    updateBCComboBox();
    
    // Mark project dirty
    setDirty(true);
    
    statusBar()->showMessage("Boundary conditions updated", 2000);
  });

  // ✅ NEW: Connect to StressData signals
  auto& stressData = Module::ProjectManager::instance().stressData();

  // 1. Stress definitions changed (add/remove/update/reorder)
  connect(&stressData, &Model::StressData::stressesChanged, this, [this]() {
    
    // Mark project dirty
    setDirty(true);

    statusBar()->showMessage("Stress periods updated", 2000);
  });

  // 2. Current stress selection changed
  connect(&stressData, &Model::StressData::currentStressChanged, this, [this](int stressId) {
    // Trigger UI update via existing slot
    onCurrentStressChanged(stressId);
  });
  // ✅ NEW: Connect to HardData signals
  auto& hardData = Module::ProjectManager::instance().hardData();

  connect(&hardData, &Model::HardData::hardDataChanged, this, [this]() {
    // Update hard data panel if it exists
    if (hardDataPanel_) {
      hardDataPanel_->refreshTable();
    }

    // Mark project dirty
    setDirty(true);

    statusBar()->showMessage("Hard data updated", 2000);
  });
  //  NEW: Connect to InitialConditionData signals
  auto& initialConditionData = Module::ProjectManager::instance().initialConditionData();

  connect(&initialConditionData, &Model::InitialConditionData::initialConditionsChanged, this, [this]() {
    // Initial condition panel already listens to its own signal
    // Just mark project dirty and show message

    setDirty(true);
    statusBar()->showMessage("Initial conditions updated", 2000);
  });
  // ✅ NEW: Connect to WellData signals
  auto& wellData = Module::ProjectManager::instance().wellData();

  connect(&wellData, &Model::WellData::wellsChanged, this, [this]() {
    // Update well visualization in VTK view
    if (vtkView_) {
      vtkView_->updateWellsVisualization();
    }

    // Update well legend counts
    updateWellLegendCounts();

    // Mark project dirty
    setDirty(true);

    statusBar()->showMessage("Wells updated", 2000);
  });
}
#include "MainWindow.h"
#include "TecplotLauncher.h"
#include "VTKView.h"
#include "BCManagerPanel.h"
#include "MaterialsPanel.h"
#include "ViewPanel.h"
#include "InfoPanel.h"
#include "LegendPanel.h"
#include "GridPanel.h"
#include "SettingsPanel.h"
#include "InitialConditionPanel.h"
#include "HardDataPanel.h"
#include "ControlPanel.h"
#include "ProjectManager.h"
#include "AboutDialog.h"
#include "version.h"
#include <QSplitter>
#include <QTabWidget>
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
  for (auto& recentFileAct : recentFileActs_) {
    recentFileAct = new QAction(this);
    recentFileAct->setVisible(false);
    connect(recentFileAct, &QAction::triggered, this, &MainWindow::onOpenRecentFile);
    fileMenu->addAction(recentFileAct);
  }

  fileMenu->addSeparator();

  const QIcon exitIcon = QIcon::fromTheme("application-exit", QIcon(":/icons/exit.png"));
  auto actExit = fileMenu->addAction(exitIcon, "E&xit");
  actExit->setShortcuts(QKeySequence::Quit);
  actExit->setStatusTip("Exit the application");
  connect(actExit, &QAction::triggered, this, &QWidget::close);

  // --- Edit Menu ---
  auto editMenu = menuBar()->addMenu("&Edit");
  // Create undo/redo actions from ProjectManager's undo stack
  auto& pm = Module::ProjectManager::instance();
  actUndo_ = pm.undoStack()->createUndoAction(this, tr("&Undo"));
  actUndo_->setShortcut(QKeySequence::Undo);

  actRedo_ = pm.undoStack()->createRedoAction(this, tr("&Redo"));
  actRedo_->setShortcut(QKeySequence::Redo);
  editMenu->addAction(actUndo_);
  editMenu->addAction(actRedo_);
  editMenu->addSeparator();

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

  // Each entry opens solver output in Tecplot; tecPlotDir_ is read when the entry is clicked
  auto pickedFile = [this](const QString& title, const QString& macro) {
    return [this, title, macro] { TecplotLauncher::plotPickedFile(this, tecPlotDir_, title, macro); };
  };
  auto simulationFile = [this](const QString& dataFile, const QString& macro) {
    return [this, dataFile, macro] { TecplotLauncher::plotSimulationFile(this, tecPlotDir_, dataFile, macro); };
  };

  // Forward submenu
  auto forwardMenu = resultMenu->addMenu("&Forward");
  forwardMenu->addAction("&State Variable Process (FwdObs-Stress.dat)", this,
                         pickedFile("Forward Observation Data File", "FwdObs-Stress#.mcr"));

  auto contourMenu = forwardMenu->addMenu("&Contour");
  contourMenu->addAction("&Hydraulic Property Field", this,
                         [this] { TecplotLauncher::plotPropertyField(this, tecPlotDir_); });
  contourMenu->addAction("&State Variable Fields (Plot-Stress.dat)", this,
                         pickedFile("Forward State Data File", "contour.mcr"));

  // Inverse submenu
  auto inverseMenu = resultMenu->addMenu("&Inverse");

  auto estimateMenu = inverseMenu->addMenu("&Estimated Fields");
  estimateMenu->addAction("Saturated Hydraulic Conductivity (&Ks)", this,
                          simulationFile("conductivity.dat", "contour.mcr"));
  estimateMenu->addAction("Specific Storage (&Ss)", this, simulationFile("storage.dat", "contour.mcr"));
  estimateMenu->addAction("&Mean Field", this, simulationFile("O-mean.dat", "mean.mcr"));
  estimateMenu->addAction("&Others (estimate.dat)", this, pickedFile("Estimate Data File", "contour.mcr"));

  auto performanceMenu = inverseMenu->addMenu("&Performance");
  auto scatterMenu = performanceMenu->addMenu("Scatter &Plot");
  scatterMenu->addAction("&Head", this, simulationFile("O-scatterplot_head.dat", "scatterplot.mcr"));
  scatterMenu->addAction("&Drawdown", this, simulationFile("O-scatterplot_drawdown.dat", "scatterplot.mcr"));
  scatterMenu->addAction("&Others (scatterplot.dat)", this, pickedFile("Scatter Plot Data File", "scatterplot.mcr"));
  performanceMenu->addAction("Iteration &Process", this, simulationFile("iteration.dat", "criteria.mcr"));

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
  auto* toolbar = addToolBar("Main Toolbar");
  toolbar->setMovable(false);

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

  // Standard edit actions
  auto actCut = toolbar->addAction(QIcon(":/icons/Cut.png"), "Cut");
  actCut->setToolTip("Cut selected content to clipboard");

  auto actCopy = toolbar->addAction(QIcon(":/icons/Copy.png"), "Copy");
  actCopy->setToolTip("Copy selected content to clipboard");

  auto actPaste = toolbar->addAction(QIcon(":/icons/Paste.png"), "Paste");
  actPaste->setToolTip("Paste content from clipboard");

  toolbar->addSeparator();

  // Run action
  toolbar->addAction(actRun_);

  toolbar->addSeparator();
  // ========== Undo/Redo actions with spacing ==========
  // Add a spacer widget for visual distance
  auto spacer1 = new QWidget(toolbar);
  spacer1->setFixedWidth(10); // 10 pixels spacing
  toolbar->addWidget(spacer1);

  // Add undo/redo actions from the ProjectManager's undo stack
  toolbar->addAction(actUndo_);
  actUndo_->setIcon(QIcon::fromTheme("edit-undo", QIcon(":/icons/Undo.png")));
  actUndo_->setToolTip("Undo last action");

  toolbar->addAction(actRedo_);
  actRedo_->setIcon(QIcon::fromTheme("edit-redo", QIcon(":/icons/Redo.png")));
  actRedo_->setToolTip("Redo last undone action");

  // Add another spacer after undo/redo
  auto spacer2 = new QWidget(toolbar);
  spacer2->setFixedWidth(30);
  toolbar->addWidget(spacer2);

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

  // ========== NEW: View Mode Toggle ==========
  toolbar->addSeparator();

  // Add spacer widget for visual distance before view model controls
  auto spacer3 = new QWidget(toolbar);
  spacer3->setFixedWidth(15); // 15 pixels spacing
  toolbar->addWidget(spacer3);

  auto* lblViewMode = new QLabel("View Mode:", this);
  toolbar->addWidget(lblViewMode);

  // View mode toggle button group
  auto* viewModeGroup = new QActionGroup(this);

  auto* actMaterialView = toolbar->addAction(QIcon(":/icons/layers.png"), "Material View"); // ✅ CHANGED: layers icon
  actMaterialView->setCheckable(true);
  actMaterialView->setChecked(true);
  actMaterialView->setToolTip("Color cells by material");
  actMaterialView->setData("material");
  viewModeGroup->addAction(actMaterialView);

  auto* actPropertyView = toolbar->addAction(QIcon(":/icons/list.png"), "Property View"); // ✅ CHANGED: list icon
  actPropertyView->setCheckable(true);
  actPropertyView->setToolTip("Color cells by hydraulic property");
  actPropertyView->setData("property");
  viewModeGroup->addAction(actPropertyView);

  connect(viewModeGroup, &QActionGroup::triggered, this, &MainWindow::onViewModeChanged);

  // ========== NEW: Property Selection ComboBox ==========
  toolbar->addSeparator();

  auto* lblProperty = new QLabel("Property:", this);
  toolbar->addWidget(lblProperty);

  propertyCombo_ = new QComboBox(this);

  // ✅ ADD ALL 20 HYDRAULIC PROPERTIES with display names and units
  propertyCombo_->addItem("Kx - Hydraulic Conductivity X", static_cast<int>(Model::HydroProperty::Kx));
  propertyCombo_->addItem("Ky - Hydraulic Conductivity Y", static_cast<int>(Model::HydroProperty::Ky));
  propertyCombo_->addItem("Kz - Hydraulic Conductivity Z", static_cast<int>(Model::HydroProperty::Kz));
  propertyCombo_->addItem("Porosity (dimensionless)", static_cast<int>(Model::HydroProperty::Porosity));
  propertyCombo_->addItem("Ss - Specific Storage", static_cast<int>(Model::HydroProperty::Ss));

  propertyCombo_->addItem("Alpha X - Van Genuchten", static_cast<int>(Model::HydroProperty::AlphaX));
  propertyCombo_->addItem("Beta X - Van Genuchten", static_cast<int>(Model::HydroProperty::BetaX));
  propertyCombo_->addItem("Alpha Y - Van Genuchten", static_cast<int>(Model::HydroProperty::AlphaY));
  propertyCombo_->addItem("Beta Y - Van Genuchten", static_cast<int>(Model::HydroProperty::BetaY));
  propertyCombo_->addItem("Alpha Z - Van Genuchten", static_cast<int>(Model::HydroProperty::AlphaZ));
  propertyCombo_->addItem("Beta Z - Van Genuchten", static_cast<int>(Model::HydroProperty::BetaZ));

  propertyCombo_->addItem("Alpha M - Moisture Curve", static_cast<int>(Model::HydroProperty::AlphaM));
  propertyCombo_->addItem("Beta M - Moisture Curve", static_cast<int>(Model::HydroProperty::BetaM));
  propertyCombo_->addItem("Saturated Water Content", static_cast<int>(Model::HydroProperty::SaturatedContent));
  propertyCombo_->addItem("Residual Water Content", static_cast<int>(Model::HydroProperty::ResidualContent));

  propertyCombo_->addItem("Longitudinal Dispersivity", static_cast<int>(Model::HydroProperty::Longitudinal));
  propertyCombo_->addItem("Transverse Dispersivity", static_cast<int>(Model::HydroProperty::Transverse));
  propertyCombo_->addItem("Molecular Diffusion", static_cast<int>(Model::HydroProperty::Diffusion));
  propertyCombo_->addItem("Bulk Density", static_cast<int>(Model::HydroProperty::BulkDensity));
  propertyCombo_->addItem("Distribution Coefficient", static_cast<int>(Model::HydroProperty::DistributionCoef));

  propertyCombo_->setEnabled(false); // Disabled in material view mode
  propertyCombo_->setMinimumWidth(200); // INCREASED: wider to show full names
  propertyCombo_->setMaximumWidth(350);

  toolbar->addWidget(propertyCombo_);

  connect(propertyCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          &MainWindow::onPropertySelectionChanged);
}

// ============ Status Bar Creation ============

void MainWindow::createStatusBar() const {
  statusBar()->showMessage("Ready");
}

// ============ Layout Creation ============
// ============ Layout Creation ============

QTabWidget* MainWindow::createLeftTabs() {
  auto leftTabs = new QTabWidget(this);
  leftTabs->setMaximumWidth(320); // Reduced from 350
  leftTabs->setMinimumWidth(300); // Reduced from 280

  // ========== TAB 1: GENERAL (with scrollable area) ==========
  auto generalWidget = new QWidget(leftTabs);
  auto generalLayout = new QVBoxLayout(generalWidget);
  generalLayout->setContentsMargins(0, 0, 0, 0);
  generalLayout->setSpacing(3); // Reduced spacing

  // Make general tab scrollable
  auto generalScrollArea = new QScrollArea(generalWidget);
  generalScrollArea->setWidgetResizable(true);
  generalScrollArea->setFrameShape(QFrame::NoFrame);
  generalScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  generalScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

  auto generalContent = new QWidget();
  auto generalContentLayout = new QVBoxLayout(generalContent);
  generalContentLayout->setContentsMargins(5, 5, 5, 5);
  generalContentLayout->setSpacing(3);

  // Grid panel - make more compact
  gridPanel_ = new GridPanel(generalContent);
  gridPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  generalContentLayout->addWidget(gridPanel_);

  connect(gridPanel_, &GridPanel::signalCreateGrid, this, &MainWindow::createUniformGrid);
  connect(gridPanel_, &GridPanel::signalUpdateSpacing, this,
          [this](const char direction, const std::vector<double>& spacing) {
            auto& gridData = Module::ProjectManager::instance().gridData();
            if (direction == 'X') {
              gridData.setXSpacing(spacing);
            } else if (direction == 'Y') {
              gridData.setYSpacing(spacing);
            } else if (direction == 'Z') {
              gridData.setZSpacing(spacing);
            }
            vtkView_->updateGrid();
            setDirty(true);
          });

  connect(gridPanel_, &GridPanel::signalRefineLayer, this,
          [this](const char direction, const int layer, const unsigned char level) {
            auto& gridData = Module::ProjectManager::instance().gridData();
            gridData.refineCellsInDirection(direction, layer, layer, level);
            vtkView_->updateGrid();
            if (viewPanel_) {
              viewPanel_->updateLayerRange(gridData.nz());
            }
            if (initialConditionPanel_) {
              initialConditionPanel_->onGridChanged();
            }
            statusBar()->showMessage(
                QString("Grid refined: %1x%2x%3").arg(gridData.nx()).arg(gridData.ny()).arg(gridData.nz()),
                3000);
            setDirty(true);
          });

  // Settings panel
  settingsPanel_ = new SettingsPanel(generalContent);
  settingsPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  generalContentLayout->addWidget(settingsPanel_);
  generalContentLayout->addStretch();

  generalScrollArea->setWidget(generalContent);
  generalLayout->addWidget(generalScrollArea);

  // ========== TAB 2: SETTING (already scrollable) ==========
  auto settingWidget = new QWidget(leftTabs);
  auto settingLayout = new QVBoxLayout(settingWidget);
  settingLayout->setContentsMargins(0, 0, 0, 0);
  settingLayout->setSpacing(0);

  auto settingScrollArea = new QScrollArea(settingWidget);
  settingScrollArea->setWidgetResizable(true);
  settingScrollArea->setFrameShape(QFrame::NoFrame);
  settingScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  settingScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

  auto settingContentWidget = new QWidget();
  auto settingContentLayout = new QVBoxLayout(settingContentWidget);
  settingContentLayout->setSpacing(3); // Reduced spacing
  settingContentLayout->setContentsMargins(5, 5, 5, 5);

  materialsPanel_ = new MaterialsPanel(settingContentWidget);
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

  connect(settingsPanel_, &SettingsPanel::signalSettingsChanged, hardDataPanel_, &HardDataPanel::updateVisibility);
  connect(settingsPanel_, &SettingsPanel::signalSettingsChanged, this, [this] { setDirty(true); });
  hardDataPanel_->updateVisibility();

  settingContentLayout->addStretch();
  settingScrollArea->setWidget(settingContentWidget);
  settingLayout->addWidget(settingScrollArea);

  // ========== TAB 3: CONTROL (with scrollable area) ==========
  auto controlWidget = new QWidget(leftTabs);
  auto controlLayout = new QVBoxLayout(controlWidget);
  controlLayout->setContentsMargins(0, 0, 0, 0);
  controlLayout->setSpacing(0);

  auto controlScrollArea = new QScrollArea(controlWidget);
  controlScrollArea->setWidgetResizable(true);
  controlScrollArea->setFrameShape(QFrame::NoFrame);
  controlScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  controlScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

  auto controlContent = new QWidget();
  auto controlContentLayout = new QVBoxLayout(controlContent);
  controlContentLayout->setContentsMargins(5, 5, 5, 5);
  controlContentLayout->setSpacing(3);

  controlPanel_ = new ControlPanel(controlContent);
  controlPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  controlContentLayout->addWidget(controlPanel_);
  controlContentLayout->addStretch();

  controlScrollArea->setWidget(controlContent);
  controlLayout->addWidget(controlScrollArea);

  connect(controlPanel_, &ControlPanel::signalCurrentStressChanged, this, &MainWindow::onCurrentStressChanged);
  connect(controlPanel_, &ControlPanel::statusMessage, statusBar(), &QStatusBar::showMessage);

  // Add tabs
  leftTabs->addTab(generalWidget, "General");
  leftTabs->addTab(settingWidget, "Setting");
  leftTabs->addTab(controlWidget, "Control");
  return leftTabs;
}

void MainWindow::createLayout() {
  // Create central splitter
  auto splitter = new QSplitter(Qt::Horizontal, this);

  // Get reference to ProjectManager's materials ONCE at the top
  auto& materialData = Module::ProjectManager::instance().materialData();

  // ========== LEFT PANEL: tabs ==========
  auto leftTabs = createLeftTabs();

  // ========== CENTER: VTK View ==========
  vtkView_ = new VTKView(&materialData.getAllMaterials(), splitter);

  // ========== RIGHT SIDE: Optimized for 1920x1080 ==========
  auto rightWidget = new QWidget(splitter);
  rightWidget->setMaximumWidth(280); // Reduced from 300
  rightWidget->setMinimumWidth(230); // Reduced from 250

  // Make entire right panel scrollable
  auto rightScrollArea = new QScrollArea(splitter);
  rightScrollArea->setWidgetResizable(true);
  rightScrollArea->setFrameShape(QFrame::NoFrame);
  rightScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  rightScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  rightScrollArea->setWidget(rightWidget);
  rightScrollArea->setMaximumWidth(280);
  rightScrollArea->setMinimumWidth(230);

  auto rightLayout = new QVBoxLayout(rightWidget);
  rightLayout->setContentsMargins(5, 5, 5, 5);
  rightLayout->setSpacing(3); // Reduced spacing

  // View Controls - make more compact
  viewPanel_ = new ViewPanel(rightWidget);
  viewPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  rightLayout->addWidget(viewPanel_);

  // Material Assignment - compact
  auto materialAssignGroup = new QGroupBox("Assign Material", rightWidget);
  materialAssignGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  auto materialAssignLayout = new QVBoxLayout(materialAssignGroup);
  materialAssignLayout->setSpacing(2);
  materialAssignLayout->setContentsMargins(5, 5, 5, 5);

  materialCombo_ = new QComboBox(rightWidget);
  materialCombo_->setToolTip("Choose material to assign");
  materialCombo_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  materialAssignLayout->addWidget(materialCombo_);

  auto btnAssignMat = new QPushButton("Assign to Selected", rightWidget);
  btnAssignMat->setToolTip("Apply material to selected cells");
  btnAssignMat->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  connect(btnAssignMat, &QPushButton::clicked, this, [this] {
    int materialId = materialCombo_->currentData().toInt();
    if (applyToAllLayers_) {
      int minLayer = viewPanel_->getMinLayer();
      int maxLayer = viewPanel_->getMaxLayer();
      vtkView_->onAssignMaterialToSelectionAllLayers(materialId, minLayer, maxLayer);
      statusBar()->showMessage(QString("Assigned material to layers %1-%2").arg(minLayer).arg(maxLayer), 3000);
    } else {
      vtkView_->onAssignMaterialToSelection(materialId);
      statusBar()->showMessage("Assigned material to selected cells", 2000);
    }
  });
  materialAssignLayout->addWidget(btnAssignMat);
  rightLayout->addWidget(materialAssignGroup);

  // BC Assignment - compact
  auto bcAssignGroup = new QGroupBox("Assign BC", rightWidget);
  bcAssignGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  auto bcAssignLayout = new QVBoxLayout(bcAssignGroup);
  bcAssignLayout->setSpacing(2);
  bcAssignLayout->setContentsMargins(5, 5, 5, 5);

  bcCombo_ = new QComboBox(rightWidget);
  bcCombo_->addItem("(Remove BC)", -1);
  bcCombo_->insertSeparator(1);
  bcCombo_->setToolTip("Choose boundary condition to assign or remove");
  bcCombo_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  bcAssignLayout->addWidget(bcCombo_);
  updateBCComboBox();

  auto btnAssignBC = new QPushButton("Assign to Selected", rightWidget);
  btnAssignBC->setToolTip("Apply BC to selected boundary nodes");
  btnAssignBC->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  connect(btnAssignBC, &QPushButton::clicked, this, [this] {
    int bcId = bcCombo_->currentData().toInt();
    auto& stressData = Module::ProjectManager::instance().stressData();
    if (!stressData.getCurrentStress()) {
      QMessageBox::warning(this, "No Active Stress",
                           "Please create and activate a stress period before assigning boundary conditions.\n\n"
                           "Go to: Stress Panel → Add Stress");
      return;
    }

    if (applyToAllLayers_) {
      auto& gridData = Module::ProjectManager::instance().gridData();
      ViewDirection currentView = vtkView_->getCurrentViewDirection();
      int maxLayers = 0;
      switch (currentView) {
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

      int minLayer = 1;
      int maxLayer = maxLayers;

      if (bcId == -1) {
        vtkView_->onRemoveBCFromSelectionAllLayers(minLayer, maxLayer);
        statusBar()->showMessage(QString("Removed BC from all layers (1-%1)").arg(maxLayer), 3000);
      } else {
        vtkView_->onAssignBCToSelectionAllLayers(bcId, minLayer, maxLayer);
        statusBar()->showMessage(QString("BC assigned to all layers (1-%1)").arg(maxLayer), 3000);
      }
    } else {
      if (bcId == -1) {
        vtkView_->onRemoveBCFromSelection();
        statusBar()->showMessage("Removed BC from selected nodes", 2000);
      } else {
        vtkView_->onAssignBCToSelection(bcId);
        statusBar()->showMessage("BC assigned to boundary nodes", 3000);
      }
    }
  });
  bcAssignLayout->addWidget(btnAssignBC);
  rightLayout->addWidget(bcAssignGroup);

  // Legends - compact with stretch
  legendPanel_ = new LegendPanel(rightWidget);
  legendPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
  rightLayout->addWidget(legendPanel_, 1);

  connect(legendPanel_, &LegendPanel::materialVisibilityChanged, vtkView_, &VTKView::setMaterialVisible);
  connect(legendPanel_, &LegendPanel::boundaryVisibilityChanged, vtkView_, &VTKView::setBoundaryConditionVisible);
  connect(legendPanel_, &LegendPanel::wellVisibilityChanged, vtkView_, &VTKView::setWellVisible);
  connect(legendPanel_, &LegendPanel::wellTypeVisibilityChanged, vtkView_, &VTKView::setWellTypeVisible);
  connect(legendPanel_, &LegendPanel::materialColorChanged, this, [this](const int materialId, const QColor& color) {
    auto& materialData = Module::ProjectManager::instance().materialData();
    const Model::MaterialDefinition* originalMat = materialData.getMaterial(materialId);
    if (originalMat) {
      Model::MaterialDefinition materialCopy = *originalMat;
      materialCopy.setColor(color);
      Module::ProjectManager::instance().updateMaterial(materialId, materialCopy);
    }
  });
  connect(vtkView_, &VTKView::propertyLegendDoubleClicked, this, &MainWindow::showPropertyLegendDialog);
  // Info Panel - compact at bottom
  infoPanel_ = new InfoPanel(rightWidget);
  infoPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  auto infoGroup = new QGroupBox("Info", rightWidget);
  infoGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  auto infoGroupLayout = new QVBoxLayout(infoGroup);
  infoGroupLayout->setContentsMargins(3, 3, 3, 3);
  infoGroupLayout->addWidget(infoPanel_);
  rightLayout->addWidget(infoGroup);

  // Add to splitter with optimized sizes for 1920x1080
  splitter->addWidget(leftTabs);
  splitter->addWidget(vtkView_);
  splitter->addWidget(rightScrollArea);

  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  splitter->setStretchFactor(2, 0);

  // Optimized initial sizes for 1920x1080 (total width ~1920)
  QList<int> sizes;
  sizes << 280 << 1380 << 260; // Total: 1920px
  splitter->setSizes(sizes);

  setCentralWidget(splitter);

  // [Rest of the signal connections remain the same...]
  // Connect VTKView signals to InfoPanel
  connect(vtkView_, &VTKView::signalCellHovered, this,
          [this](const long cellId, const double x, const double y, const double z) {
            if (cellId < 0) {
              infoPanel_->clearInfo();
            } else {
              auto& materialData = Module::ProjectManager::instance().materialData();
              auto& gridData = Module::ProjectManager::instance().gridData();
              int materialId = materialData.getCellMaterialId(cellId);
              QString materialName = "Not Assigned";
              if (materialId == 0) {
                materialName = "Not_Used";
              } else {
                if (const Model::MaterialDefinition* mat = materialData.getMaterial(materialId)) {
                  materialName = QString::fromStdString(mat->name());
                } else {
                  materialName = QString("ID %1 (Not Found)").arg(materialId);
                }
              }

              // ✅ NEW: Show property value if in property view mode
              QString html = QString("<b>Cell ID:</b> %1<br><b>Position:</b> (%2, %3, %4)<br><b>Material:</b> %5")
                             .arg(cellId)
                             .arg(x, 0, 'f', 2)
                             .arg(y, 0, 'f', 2)
                             .arg(z, 0, 'f', 2)
                             .arg(materialName);

              // ✅ ADD: Show current property value in property view mode
              if (vtkView_ && vtkView_->getCurrentViewMode() == VTKView::ViewMode::Property) {
                Model::HydroProperty currentProp = vtkView_->getCurrentProperty();
                QString propName = QString::fromStdString(Model::getHydroPropertyDisplayName(currentProp));

                // Get the actual cell property value from GridData
                double propValue = gridData.getCellProperty(cellId, currentProp);

                html += QString("<br><b>%1:</b> %2")
                        .arg(propName)
                        .arg(propValue, 0, 'E', 4); // Scientific notation with 4 decimals
              }

              infoPanel_->setInfo(html);
            }
          });

  connect(vtkView_, &VTKView::signalNodeHovered, this,
          [this](const vtkIdType nodeId, [[maybe_unused]] int bcId, const QString& bcType, const double x,
                 const double y, const double z) {
            QString html = QString("<b>BC Node:</b> %1<br><b>Position:</b> (%2, %3, %4)<br><b>BC Type:</b> %5")
                           .arg(nodeId)
                           .arg(x, 0, 'f', 2)
                           .arg(y, 0, 'f', 2)
                           .arg(z, 0, 'f', 2)
                           .arg(bcType);
            infoPanel_->setInfo(html);
          });

  connect(vtkView_, &VTKView::signalWellHovered, this,
          [this]([[maybe_unused]] int wellId, const QString& wellName, const QString& wellType, const double x,
                 const double y,
                 const double z) {
            QString html = QString("<b>Well:</b> %1<br><b>Type:</b> %2<br><b>Coordinates:</b> (%3, %4, %5)")
                           .arg(wellName)
                           .arg(wellType)
                           .arg(x, 0, 'f', 2)
                           .arg(y, 0, 'f', 2)
                           .arg(z, 0, 'f', 2);
            infoPanel_->setInfo(html);
          });

  connect(vtkView_, &VTKView::signalCellPicked, this,
          [this](const long cellId, const double x, const double y, const double z) {
            auto& materialData = Module::ProjectManager::instance().materialData();
            int materialId = materialData.getCellMaterialId(cellId);
            QString materialName = "Not Assigned";
            if (materialId == 0) {
              materialName = "Not_Used";
            } else {
              if (const Model::MaterialDefinition* mat = materialData.getMaterial(materialId)) {
                materialName = QString::fromStdString(mat->name());
              } else {
                materialName = QString("ID %1 (Not Found)").arg(materialId);
              }
            }
            QString html = QString(
                               "<b>Selected Cell ID:</b> %1<br><b>Position:</b> (%2, %3, %4)<br><b>Material:</b> %5")
                           .arg(cellId)
                           .arg(x, 0, 'f', 2)
                           .arg(y, 0, 'f', 2)
                           .arg(z, 0, 'f', 2)
                           .arg(materialName);
            infoPanel_->setInfo(html);
          });

  connect(&Module::ProjectManager::instance().gridData(), &Model::GridData::cellPropertiesChanged, vtkView_,
          &VTKView::updatePropertyVisualization);

  // ViewPanel signal connections
  connect(viewPanel_, &ViewPanel::signalDefaultView, this, [this] {
    vtkView_->resetCamera();
    vtkView_->setView(ViewDirection::Top);
    viewPanel_->setViewDirection(ViewDirection::Top);
    statusBar()->showMessage("Default view: Zoom extent, view from top", 2000);
  });

  connect(viewPanel_, &ViewPanel::signalSetView, this, [this](ViewDirection dir) {
    vtkView_->setView(dir);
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

  connect(viewPanel_, &ViewPanel::signalLayerRangeChanged, this, [this](const int minLayer, const int maxLayer) {
    vtkView_->setVisibleLayerRange(minLayer, maxLayer);
    statusBar()->showMessage(QString("Visible layers: %1 to %2").arg(minLayer).arg(maxLayer), 2000);
  });

  connect(viewPanel_, &ViewPanel::signalApplyToAllLayersChanged, this, [this](const bool enabled) {
    applyToAllLayers_ = enabled;
    statusBar()->showMessage(
        enabled ? "Material assignment will apply to all visible layers" : "Material assignment only to selected cells",
        2000);
  });

  if (viewPanel_ && vtkView_) {
    connect(viewPanel_, &ViewPanel::signalToggleCellBoundaries, vtkView_, &VTKView::onToggleCellBoundaries);
    connect(viewPanel_, &ViewPanel::signalEnableCellPicking, this, [this] {
      vtkView_->enableCellPicking();
      statusBar()->showMessage("Cell picking enabled (Shift=add, Ctrl=remove)", 2000);
    });
    connect(viewPanel_, &ViewPanel::signalEnableNodePicking, this, [this] { vtkView_->enableNodePicking(); });
    connect(viewPanel_, &ViewPanel::signalEnablePolygonSelection, this,
            [this] { vtkView_->enablePolygonSelection(); });
    connect(viewPanel_, &ViewPanel::signalDisablePickingMode, this, [this] { vtkView_->disablePickingMode(); });
    connect(viewPanel_, &ViewPanel::signalClearSelection, this, [this] { vtkView_->onClearCellSelection(); });
  }

  // MaterialData signal connections
  connect(&materialData, &Model::MaterialData::materialsChanged, this, [this] {
    auto& matData = Module::ProjectManager::instance().materialData();
    const auto& materials = matData.getAllMaterials();
    materialsPanel_->updateMaterialsList();
    legendPanel_->setMaterials(materials);
    vtkView_->onMaterialsModified();
    materialCombo_->clear();
    for (const auto& mat : materials) {
      materialCombo_->addItem(QString::fromStdString(mat.name()), mat.id());
    }
    setDirty(true);
    statusBar()->showMessage("Materials updated", 2000);
  });

  connect(&materialData, &Model::MaterialData::materialAssignmentsChanged, this, [this] {
    auto& matData = Module::ProjectManager::instance().materialData();
    auto cellAssignments = matData.getAllCellAssignments();
    materialsPanel_->updateMaterialUsage(cellAssignments);
    setDirty(true);
    statusBar()->showMessage("Material assignments updated", 2000);
  });
  connect(viewPanel_, &ViewPanel::signalEnablePolygonSelection, this, [this] {
    vtkView_->enablePolygonSelection();
    statusBar()->showMessage("Polygon selection enabled", 2000);
  });

  connect(vtkView_, &VTKView::signalNodePicked, this,
          [this](const vtkIdType nodeId, const double x, const double y, const double z) {
            QString html = QString("<b>Selected Node ID:</b> %1<br><b>Position:</b> (%2, %3, %4)")
                           .arg(nodeId)
                           .arg(x, 0, 'f', 2)
                           .arg(y, 0, 'f', 2)
                           .arg(z, 0, 'f', 2);
            infoPanel_->setInfo(html);
            statusBar()->showMessage(QString("Node %1 selected").arg(nodeId), 2000);
          });

  // BoundaryConditionData signal connections
  auto& bcData = Module::ProjectManager::instance().bcData();
  connect(&bcData, &Model::BoundaryConditionData::bcsChanged, this, [this] {
    auto& bcData = Module::ProjectManager::instance().bcData();
    if (bcPanel_) {
      bcPanel_->refreshBCList();
    }
    if (legendPanel_) {
      legendPanel_->setBoundaryConditions(bcData.getAllBCs());
    }
    updateBCComboBox();
    setDirty(true);
    statusBar()->showMessage("Boundary conditions updated", 2000);
  });
  // Refresh BC node counts whenever assignments change (assign/remove from nodes)
  connect(&Module::ProjectManager::instance(), &Module::ProjectManager::bcAssignmentsChanged, this, [this] {
    if (bcPanel_) {
      bcPanel_->refreshBCList();
    }
    setDirty(true);
  });
  // StressData signal connections
  auto& stressData = Module::ProjectManager::instance().stressData();
  connect(&stressData, &Model::StressData::stressesChanged, this, [this] {
    setDirty(true);
    statusBar()->showMessage("Stress periods updated", 2000);
  });
  connect(&stressData, &Model::StressData::currentStressChanged, this,
          [this](const int stressId) { onCurrentStressChanged(stressId); });

  // HardData signal connections
  auto& hardData = Module::ProjectManager::instance().hardData();
  connect(&hardData, &Model::HardData::hardDataChanged, this, [this] {
    if (hardDataPanel_) {
      hardDataPanel_->refreshTable();
    }
    setDirty(true);
    statusBar()->showMessage("Hard data updated", 2000);
  });

  // InitialConditionData signal connections
  auto& initialConditionData = Module::ProjectManager::instance().initialConditionData();
  connect(&initialConditionData, &Model::InitialConditionData::initialConditionsChanged, this, [this] {
    setDirty(true);
    statusBar()->showMessage("Initial conditions updated", 2000);
  });

  // WellData signal connections
  auto& wellData = Module::ProjectManager::instance().wellData();
  connect(&wellData, &Model::WellData::wellsChanged, this, [this] {
    if (vtkView_) {
      vtkView_->updateWellsVisualization();
    }
    if (legendPanel_) {
      legendPanel_->refreshWellCounts();
    }
    setDirty(true);
    statusBar()->showMessage("Wells updated", 2000);
  });
}


// Implement these new slots in MainWindow.cpp

void MainWindow::onViewModeChanged(QAction* action) const {
  QString mode = action->data().toString();

  if (mode == "material") {
    // Material view mode
    propertyCombo_->setEnabled(false);
    if (vtkView_) {
      vtkView_->setViewMode(VTKView::ViewMode::Material);
    }

    statusBar()->showMessage("Material View: Cells colored by material assignment");

  } else if (mode == "property") {
    // Property view mode
    propertyCombo_->setEnabled(true);
    if (vtkView_) {
      auto property = static_cast<Model::HydroProperty>(propertyCombo_->currentData().toInt());
      vtkView_->setViewMode(VTKView::ViewMode::Property, property);
    }
    statusBar()->showMessage("Property View: Cells colored by hydraulic property");
  }
}


void MainWindow::onPropertySelectionChanged(const int index) const {
  if (index < 0 || !propertyCombo_->isEnabled()) {
    return;
  }

  auto property = static_cast<Model::HydroProperty>(propertyCombo_->currentData().toInt());

  if (vtkView_) {
    vtkView_->setPropertyToVisualize(property);
  }

  statusBar()->showMessage(QString("Viewing: %1").arg(propertyCombo_->currentText()));
}
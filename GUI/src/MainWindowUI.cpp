#include "MainWindow.h"
#include "ProjectStatusBar.h"
#include "ThemeLoader.h"
#include "TecplotLauncher.h"
#include <QVBoxLayout>
#include "VTKView.h"
#include "SelectionAssign.h"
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
#include <QSignalBlocker>
#include <QActionGroup>
#include <QIcon>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include <QMessageBox>
#include <QScrollArea>
#include <QTimer>
#include <QStackedWidget>
#include <QFrame>
#include <QFormLayout>
#include <QGridLayout>

namespace {
constexpr QMargins sidebarMargins(Theme::sidebarInset, Theme::sidebarInset, Theme::sidebarInset, Theme::sidebarInset);
}
// ============ Menu Creation ============
// ============ Status Bar Creation ============

void MainWindow::createStatusBar() {
  setStatusBar(new ProjectStatusBar(this));
  statusBar()->showMessage("Ready");
}

// ============ Layout Creation ============
// ============ Layout Creation ============

QTabWidget* MainWindow::createLeftTabs() {
  auto leftTabs = new QTabWidget(this);
  leftTabs->setObjectName("leftTabs");
  leftTabs->setMaximumWidth(400);
  leftTabs->setMinimumWidth(380);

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
  generalContentLayout->setContentsMargins(sidebarMargins);
  generalContentLayout->setSpacing(Theme::sidebarSectionSpacing);

  // Grid panel - make more compact
  gridPanel_ = new GridPanel(generalContent, &projectRefreshNotifier_);
  gridPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  generalContentLayout->addWidget(gridPanel_);

  connect(gridPanel_, &GridPanel::signalCreateGrid, this, &MainWindow::createUniformGrid);
  connect(gridPanel_, &GridPanel::signalAxisEditApplied, this, [this] {
    const auto& gridData = Module::ProjectManager::instance().gridData();
    statusBar()->showMessage(
        QString("Grid updated: %1x%2x%3").arg(gridData.nx()).arg(gridData.ny()).arg(gridData.nz()), 3000);
  });

  // Settings panel
  settingsPanel_ = new SettingsPanel(generalContent, &projectRefreshNotifier_);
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
  settingContentLayout->setSpacing(Theme::sidebarSectionSpacing);
  settingContentLayout->setContentsMargins(sidebarMargins);

  materialsPanel_ = new MaterialsPanel(settingContentWidget, &projectRefreshNotifier_);
  materialsPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  settingContentLayout->addWidget(materialsPanel_);

  // Hard data refines the material properties, so it sits directly under Materials (inverse models only).
  hardDataPanel_ = new HardDataPanel(settingContentWidget, &projectRefreshNotifier_);
  hardDataPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  settingContentLayout->addWidget(hardDataPanel_);

  bcPanel_ = new BCManagerPanel(settingContentWidget, &projectRefreshNotifier_);
  bcPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  settingContentLayout->addWidget(bcPanel_);

  initialConditionPanel_ = new InitialConditionPanel(settingContentWidget, &projectRefreshNotifier_);
  initialConditionPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  settingContentLayout->addWidget(initialConditionPanel_);

  connect(settingsPanel_, &SettingsPanel::signalSettingsChanged, this, &MainWindow::refreshSettingsConsumers);
  // Undo/redo of a settings, time-step or output-control edit: the panel shows the restored values, then the
  // consumers follow, as after an edit in the panel.
  connect(&Module::ProjectManager::instance(), &Module::ProjectManager::settingsRestoredByHistory, this, [this] {
    settingsPanel_->loadSettings();
    refreshSettingsConsumers();
  });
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
  controlContentLayout->setContentsMargins(sidebarMargins);
  controlContentLayout->setSpacing(Theme::sidebarSectionSpacing);

  controlPanel_ = new ControlPanel(controlContent, &projectRefreshNotifier_);
  controlPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  controlContentLayout->addWidget(controlPanel_);
  controlContentLayout->addStretch();

  controlScrollArea->setWidget(controlContent);
  controlLayout->addWidget(controlScrollArea);

  connect(controlPanel_, &ControlPanel::statusMessage, statusBar(), &QStatusBar::showMessage);

  // Add tabs
  leftTabs->addTab(generalWidget, "Grid");
  leftTabs->addTab(settingWidget, "Properties");
  leftTabs->addTab(controlWidget, "Run Setup"); // settings only; the toolbar button starts the run
  // Tab content grows as the project fills in, so re-measure when a tab is shown
  connect(leftTabs, &QTabWidget::currentChanged, this,
          [this] { QTimer::singleShot(0, this, &MainWindow::updateSidebarMinimumSize); });
  for (auto* g : leftTabs->findChildren<QGroupBox*>()) {
    if (!g->title().isEmpty() && !g->parentWidget()->inherits("QGroupBox")) Theme::makeCollapsible(g);
  }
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

  // Add to splitter with optimized sizes for 1920x1080
  auto* leftColumn = new QWidget(splitter);
  auto* leftColumnLayout = new QVBoxLayout(leftColumn);
  leftColumnLayout->setContentsMargins(sidebarMargins);
  leftColumnLayout->setSpacing(8);
  leftColumnLayout->addWidget(leftTabs);
  leftColumn->setMaximumWidth(leftTabs->maximumWidth() + 2 * Theme::sidebarInset);

  auto* rightColumn = new QWidget(splitter);
  auto* rightColumnLayout = new QVBoxLayout(rightColumn);
  rightColumnLayout->setContentsMargins(sidebarMargins);
  rightScrollArea_ = createRightDock();
  rightColumnLayout->addWidget(rightScrollArea_, 1);

  // Inspect: its own pane, always visible at the bottom of the right column
  auto* infoGroup = new QGroupBox(tr("Inspect"), rightColumn);
  infoGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  auto* infoGroupLayout = new QVBoxLayout(infoGroup);
  infoGroupLayout->setContentsMargins(0, 0, 0, 0);
  infoPanel_ = new InfoPanel(infoGroup);
  infoPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  infoGroupLayout->addWidget(infoPanel_);
  rightColumnLayout->addWidget(infoGroup);
  rightColumn->setMaximumWidth(320); // wide enough that Pick and Assign and Visibility are not clipped

  splitter->addWidget(leftColumn);
  splitter->addWidget(vtkView_);
  splitter->addWidget(rightColumn);

  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  splitter->setStretchFactor(2, 0);

  // Optimized initial sizes for 1920x1080 (total width ~1920)
  QList<int> sizes;
  sizes << 400 << 1200 << 320; // Total: 1920px
  splitter->setSizes(sizes);

  setCentralWidget(splitter);


  connectVTKSignals();
  connectViewPanelSignals();
  connectModelSignals();
}

QScrollArea* MainWindow::createRightDock() {
  // ========== RIGHT SIDE: Optimized for 1920x1080 ==========
  auto rightWidget = new QWidget(this); // reparented to the scroll area by setWidget

  // Make entire right panel scrollable
  auto rightScrollArea = new QScrollArea(this);
  rightScrollArea->setWidgetResizable(true);
  Theme::setRole(rightScrollArea, "sidebarPane");
  rightScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  rightScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  rightScrollArea->setWidget(rightWidget);
  rightScrollArea->setMinimumWidth(232);

  auto rightLayout = new QVBoxLayout(rightWidget);
  rightLayout->setContentsMargins(sidebarMargins);
  rightLayout->setSpacing(Theme::sidebarSectionSpacing);

  // View Controls - make more compact
  viewPanel_ = new ViewPanel(rightWidget);
  viewPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  rightLayout->addWidget(viewPanel_);

  auto* assignment = new QStackedWidget(rightWidget);
  assignment->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  auto* assignmentLayout = new QHBoxLayout();
  assignmentLayout->addWidget(assignment);
  viewPanel_->addAssignmentControls(assignmentLayout);
  auto* assignmentHint = new QLabel(tr("Nodes → boundary conditions · Cells → materials"), assignment);
  Theme::setRole(assignmentHint, "muted");
  assignment->addWidget(assignmentHint);

  auto* materialPage = new QWidget(assignment);
  auto* materialRow = new QHBoxLayout(materialPage);
  materialRow->setContentsMargins(0, 0, 0, 0);
  materialRow->setSpacing(Theme::sidebarFieldSpacing);
  assignment->addWidget(materialPage);
  materialCombo_ = new QComboBox(materialPage);
  materialCombo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  materialCombo_->setToolTip("Choose material to assign");
  materialCombo_->setAccessibleName(tr("Material for selected cells"));
  materialCombo_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  materialRow->addWidget(materialCombo_, 1);

  auto* btnAssignMat = new QPushButton(tr("Assign"), materialPage);
  btnAssignMat->setAccessibleName(tr("Assign Material"));
  Theme::setRole(btnAssignMat, "action");
  btnAssignMat->setToolTip("Apply material to selected cells");
  connect(btnAssignMat, &QPushButton::clicked, this, [this] {
    const auto r = SelectionAssign::material(vtkView_, materialCombo_->currentData().toInt(), applyToAllLayers_,
                                         this);
    statusBar()->showMessage(r.message, r.timeoutMs);
  });
  materialRow->addWidget(btnAssignMat);

  auto* boundaryPage = new QWidget(assignment);
  auto* boundaryRow = new QHBoxLayout(boundaryPage);
  boundaryRow->setContentsMargins(0, 0, 0, 0);
  boundaryRow->setSpacing(Theme::sidebarFieldSpacing);
  assignment->addWidget(boundaryPage);
  bcCombo_ = new QComboBox(boundaryPage);
  bcCombo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  bcCombo_->setToolTip("Choose the boundary condition to assign");
  bcCombo_->setAccessibleName(tr("Boundary condition for selected nodes"));
  bcCombo_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  boundaryRow->addWidget(bcCombo_, 1);
  updateBCComboBox();

  // Assign BC applies the chosen BC; Remove BC clears it. Each button has one verb.
  auto runBoundaryEdit = [this](const int bcId) {
    const auto r = SelectionAssign::boundaryCondition(vtkView_, bcId, applyToAllLayers_, this);
    if (!r.message.isEmpty()) {
      statusBar()->showMessage(r.message, r.timeoutMs);
    }
  };
  btnAssignBC_ = new QPushButton(tr("Assign BC"), boundaryPage);
  btnAssignBC_->setAccessibleName(tr("Assign Boundary Condition"));
  btnAssignBC_->setToolTip(tr("Assign the chosen boundary condition to the selected nodes"));
  Theme::setRole(btnAssignBC_, "action");
  connect(btnAssignBC_, &QPushButton::clicked, this, [this, runBoundaryEdit] {
    runBoundaryEdit(bcCombo_->currentData().toInt());
  });
  boundaryRow->addWidget(btnAssignBC_);

  auto* btnRemoveBC = new QPushButton(tr("Remove BC"), boundaryPage);
  btnRemoveBC->setAccessibleName(tr("Remove Boundary Condition"));
  btnRemoveBC->setToolTip(tr("Remove the boundary condition from the selected nodes"));
  constexpr int kRemoveBC = -1;  // runBoundaryEdit's id for removing the BC from the selected nodes
  connect(btnRemoveBC, &QPushButton::clicked, this, [runBoundaryEdit] { runBoundaryEdit(kRemoveBC); });
  boundaryRow->addWidget(btnRemoveBC);

  connect(bcCombo_, &QComboBox::currentIndexChanged, this, [this] { updateAssignBCState(); });
  updateAssignBCState();
  connect(vtkView_, &VTKView::createGridRequested, this, [this] {
    if (auto* tabs = findChild<QTabWidget*>("leftTabs")) {
      tabs->setCurrentIndex(0); // Grid tab
    }
    gridPanel_->onCreateUniformGrid();
  });
  connect(vtkView_, &VTKView::signalPickingModeChanged, assignment,
          [this, assignment, assignmentHint, materialPage, boundaryPage] {
    const auto target = vtkView_->pickingTarget();
    if (target == SelectionMode::Cell) assignment->setCurrentWidget(materialPage);
    else if (target == SelectionMode::Node) assignment->setCurrentWidget(boundaryPage);
    else assignment->setCurrentWidget(assignmentHint);
    viewPanel_->showPickingMode(vtkView_->getPickingMode(), target);
    infoPanel_->setPickTarget(target);
  });

  for (auto* g : rightWidget->findChildren<QGroupBox*>()) {
    if (!g->title().isEmpty()) Theme::makeCollapsible(g);
  }

  viewPanel_->addVisibilityControls(rightLayout);
  legendPanel_ = new LegendPanel(rightWidget);
  legendPanel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  rightLayout->addWidget(legendPanel_);
  rightLayout->addStretch();

  connect(legendPanel_, &LegendPanel::materialVisibilityChanged, vtkView_, &VTKView::setMaterialVisible);
  connect(legendPanel_, &LegendPanel::materialVisibilityReset, vtkView_, &VTKView::setMaterialVisibilityStates);
  connect(legendPanel_, &LegendPanel::boundaryVisibilityChanged, vtkView_, &VTKView::setBoundaryConditionVisible);
  connect(legendPanel_, &LegendPanel::boundaryVisibilityReset, vtkView_,
          &VTKView::setBoundaryConditionVisibilityStates);
  connect(legendPanel_, &LegendPanel::boundaryColorChanged, this, [](const int bcId, const QColor& color) {
    auto& project = Module::ProjectManager::instance();
    if (const auto* bc = project.bcData().getBC(bcId)) {
      auto updated = *bc;
      updated.setColor(color.red(), color.green(), color.blue());
      project.updateBC(bcId, updated);
    }
  });
  connect(legendPanel_, &LegendPanel::wellVisibilityChanged, vtkView_, &VTKView::setWellVisible);
  connect(legendPanel_, &LegendPanel::wellTypeVisibilityChanged, vtkView_, &VTKView::setWellTypeVisible);
  connect(legendPanel_, &LegendPanel::materialColorChanged, this, [](const int materialId, const QColor& color) {
    auto& materialData = Module::ProjectManager::instance().materialData();
    const Model::MaterialDefinition* originalMat = materialData.getMaterial(materialId);
    if (originalMat) {
      Model::MaterialDefinition materialCopy = *originalMat;
      materialCopy.setColor(color);
      Module::ProjectManager::instance().updateMaterial(materialId, materialCopy);
    }
  });
  connect(vtkView_, &VTKView::propertyLegendDoubleClicked, this, &MainWindow::showPropertyLegendDialog);
  return rightScrollArea;
}

namespace {
QString materialDisplayName(const long cellId) {
  auto& materialData = Module::ProjectManager::instance().materialData();
  const int materialId = materialData.getCellMaterialId(cellId);
  if (materialId == 0) {
    return "Not_Used";
  }
  if (const Model::MaterialDefinition* mat = materialData.getMaterial(materialId)) {
    return QString::fromStdString(mat->name());
  }
  return QString("ID %1 (Not Found)").arg(materialId);
}
} // namespace

void MainWindow::connectVTKSignals() {
  // Connect VTKView signals to InfoPanel
  connect(vtkView_, &VTKView::signalCellHovered, this,
          [this](const long cellId, const double x, const double y, const double z) {
            if (cellId < 0) {
              infoPanel_->clearInfo();
              return;
            }
            QString propName;
            double propValue = 0.0;
            if (vtkView_->getCurrentViewMode() == VTKView::ViewMode::Property) {
              const Model::HydroProperty prop = vtkView_->getCurrentProperty();
              propName = QString::fromStdString(Model::getHydroPropertyDisplayName(prop));
              propValue = Module::ProjectManager::instance().gridData().getCellProperty(cellId, prop);
            }
            infoPanel_->showCellInfo("Cell ID", cellId, x, y, z, materialDisplayName(cellId), propName, propValue);
          });

  connect(vtkView_, &VTKView::signalNodeHovered, this,
          [this](const vtkIdType nodeId, [[maybe_unused]] int bcId, const QString& bcType, const double x,
                 const double y, const double z) { infoPanel_->showNodeInfo(nodeId, bcType, x, y, z); });

  connect(vtkView_, &VTKView::signalWellHovered, this,
          [this]([[maybe_unused]] int wellId, const QString& wellName, const QString& wellType, const double x,
                 const double y, const double z) { infoPanel_->showWellInfo(wellName, wellType, x, y, z); });

  connect(vtkView_, &VTKView::signalCellPicked, this,
          [this](const long cellId, const double x, const double y, const double z) {
            infoPanel_->showCellInfo("Selected Cell ID", cellId, x, y, z, materialDisplayName(cellId));
          });

  connect(&Module::ProjectManager::instance().gridData(), &Model::GridData::cellPropertiesChanged, vtkView_,
          &VTKView::updatePropertyVisualization);
}

void MainWindow::connectViewPanelSignals() {
  // ViewPanel signal connections
  const auto applyView = [this](ViewDirection direction) {
    vtkView_->setView(direction);
    viewPanel_->updateLayerRange(vtkView_->maxLayerCount());
  };
  connect(viewPanel_, &ViewPanel::signalDefaultView, this, [this, applyView] {
    viewPanel_->setViewDirection(ViewDirection::Top);
    applyView(ViewDirection::Top);
    vtkView_->resetCamera();
    statusBar()->showMessage("Default view: Zoom extent, view from top", 2000);
  });

  connect(vtkView_, &VTKView::signalViewRotated, viewPanel_, &ViewPanel::showCustomView);

  connect(viewPanel_, &ViewPanel::signalSetView, this, [this, applyView](ViewDirection dir) {
    applyView(dir);
    const char* viewNames[] = {"Top", "Bottom", "Front", "Back", "Left", "Right"};
    statusBar()->showMessage(QString("View set to: %1").arg(viewNames[static_cast<int>(dir)]), 2000);
  });

  connect(viewPanel_, &ViewPanel::signalLayerRangeChanged, this, [this](const int minLayer, const int maxLayer) {
    vtkView_->setVisibleLayerRange(minLayer, maxLayer);
    statusBar()->showMessage(QString("Visible layers: %1 to %2").arg(minLayer).arg(maxLayer), 2000);
  });

  connect(viewPanel_, &ViewPanel::signalApplyToAllLayersChanged, this, [this](const bool enabled) {
    applyToAllLayers_ = enabled;
  });

  if (viewPanel_ && vtkView_) {
    connect(viewPanel_, &ViewPanel::signalToggleCellBoundaries, vtkView_, &VTKView::onToggleCellBoundaries);
    connect(vtkView_, &VTKView::cellBoundariesVisibilityChanged, viewPanel_, &ViewPanel::setShowCellBoundaries);
    connect(vtkView_, &VTKView::cellBoundariesVisibilityChanged, this, [this](const bool visible) {
      const QSignalBlocker blocker(actShowEdges_);
      actShowEdges_->setChecked(visible);
    });
    connect(viewPanel_, &ViewPanel::signalEnableCellPicking, vtkView_, &VTKView::enableCellPicking);
    connect(viewPanel_, &ViewPanel::signalEnableNodePicking, this, [this] { vtkView_->enableNodePicking(); });
    connect(viewPanel_, &ViewPanel::signalDisablePickingMode, this, [this] { vtkView_->disablePickingMode(); });
    connect(viewPanel_, &ViewPanel::signalClearSelection, this, [this] { vtkView_->onClearCellSelection(); });
  }
}

void MainWindow::connectModelSignals() {
  auto& materialData = Module::ProjectManager::instance().materialData();
  // MaterialData signal connections
  connect(&materialData, &Model::MaterialData::materialsChanged, this, [this] {
    auto& matData = Module::ProjectManager::instance().materialData();
    const auto& materials = matData.getAllMaterials();
    materialsPanel_->updateMaterialsList();
    legendPanel_->setMaterials(materials, true); // an edit must not reveal hidden materials
    vtkView_->onMaterialsModified();
    updateMaterialComboBox(); // same fill as startup: swatches and the "No material" label
    statusBar()->showMessage("Materials updated", 2000);
  });

  // Spacing and refine edits, and their undo/redo, all refresh through this one slot.
  connect(&Module::ProjectManager::instance(), &Module::ProjectManager::dirtyChanged, this, [this] { updateMenuState(); });
  connect(&Module::ProjectManager::instance(), &Module::ProjectManager::projectReplaced, this,
          &MainWindow::onProjectReplaced);
  connect(&Module::ProjectManager::instance(), &Module::ProjectManager::gridChanged, this, [this](const bool spacingOnly) {
    if (gridPanel_) {
      gridPanel_->updateGridInfo(); // summary, cached spacing and an open editor follow undo/redo too
    }
    vtkView_->updateGrid(spacingOnly);
    // gridChanged is only an edit or its undo/redo (creation and load reset the range themselves): keep the user's
    // range on the replacement grid, clamped if refinement changed the layer count. View state, so no undo, no dirty.
    if (viewPanel_) {
      viewPanel_->keepLayerRange(vtkView_->maxLayerCount());
    }
    if (initialConditionPanel_) {
      initialConditionPanel_->refreshNodeCount(); // node count only: pending flux inputs survive edits and undo/redo
    }
  });

  // Assign, and its undo/redo, signal on the manager: refresh the usage table and the viewport.
  connect(&Module::ProjectManager::instance(), &Module::ProjectManager::materialAssignmentsChanged, this, [this] {
    materialsPanel_->updateMaterialUsage(Module::ProjectManager::instance().materialData().getAllCellAssignments());
    vtkView_->onMaterialAssignmentsModified();
  });
  connect(viewPanel_, &ViewPanel::signalEnablePolygonSelection, this, [this] {
    if (!vtkView_->enablePolygonSelection()) {
      viewPanel_->showPickingMode(vtkView_->getPickingMode(), vtkView_->pickingTarget());
      statusBar()->showMessage("Polygon needs Node or Cell picking first", 3000);
      return;
    }
  });

  connect(vtkView_, &VTKView::signalNodePicked, this,
          [this](const vtkIdType nodeId, const double x, const double y, const double z, const bool selected) {
            if (!selected) {
              infoPanel_->clearInfo();
              static_cast<ProjectStatusBar*>(statusBar())->showNodeSelection(nodeId, false);
              return;
            }
            QString html = QString("<b>Selected Node ID:</b> %1<br><b>Position:</b> (%2, %3, %4)")
                           .arg(nodeId)
                           .arg(x, 0, 'f', 2)
                           .arg(y, 0, 'f', 2)
                           .arg(z, 0, 'f', 2);
            infoPanel_->setInfo(html);
            static_cast<ProjectStatusBar*>(statusBar())->showNodeSelection(nodeId, true);
          });

  // BoundaryConditionData signal connections
  auto& bcData = Module::ProjectManager::instance().bcData();
  connect(&bcData, &Model::BoundaryConditionData::bcsChanged, this, [this] {
    auto& bcData = Module::ProjectManager::instance().bcData();
    if (bcPanel_) {
      bcPanel_->refreshBCList();
    }
    if (legendPanel_) {
      legendPanel_->setBoundaryConditions(bcData.getAllBCs(), true); // an edit must not reveal hidden BCs
    }
    vtkView_->onBoundaryConditionsModified();
    updateBCComboBox();
    statusBar()->showMessage("Boundary conditions updated", 2000);
  });
  // Refresh BC usage and the node markers whenever assignments change (assign/remove, undo/redo)
  connect(&Module::ProjectManager::instance(), &Module::ProjectManager::bcAssignmentsChanged, this, [this] {
    if (bcPanel_) {
      if (const Model::Stress* current = Module::ProjectManager::instance().stressData().getCurrentStress()) {
        bcPanel_->updateBCUsage(current->nodeBCAssignments);
      }
      bcPanel_->refreshBCList();
    }
    vtkView_->onBoundaryConditionsModified();
  });
  // StressData signal connections
  auto& stressData = Module::ProjectManager::instance().stressData();
  connect(&stressData, &Model::StressData::stressesChanged, this, [this] {
    if (controlPanel_) controlPanel_->refreshWells();
    refreshWells();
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
    statusBar()->showMessage("Hard data updated", 2000);
  });

  // InitialConditionData signal connections
  auto& initialConditionData = Module::ProjectManager::instance().initialConditionData();
  connect(&initialConditionData, &Model::InitialConditionData::initialConditionsChanged, this, [this] {
    statusBar()->showMessage("Initial conditions updated", 2000);
  });

  // WellData signal connections
  auto& wellData = Module::ProjectManager::instance().wellData();
  connect(&wellData, &Model::WellData::wellsChanged, this, [this] {
    refreshWells();
    statusBar()->showMessage("Wells updated", 2000);
  });
}

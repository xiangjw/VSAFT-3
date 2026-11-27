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

  auto rightScrollArea = createRightDock();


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


  connectVTKSignals();
  connectViewPanelSignals();
  connectModelSignals();
}

QScrollArea* MainWindow::createRightDock() {
  // ========== RIGHT SIDE: Optimized for 1920x1080 ==========
  auto rightWidget = new QWidget(this); // reparented to the scroll area by setWidget
  rightWidget->setMaximumWidth(280); // Reduced from 300
  rightWidget->setMinimumWidth(230); // Reduced from 250

  // Make entire right panel scrollable
  auto rightScrollArea = new QScrollArea(this);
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
  return rightScrollArea;
}

void MainWindow::connectVTKSignals() {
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
}

void MainWindow::connectViewPanelSignals() {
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
}

void MainWindow::connectModelSignals() {
  auto& materialData = Module::ProjectManager::instance().materialData();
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
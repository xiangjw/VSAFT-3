#include "MainWindow.h"
#include <QSignalBlocker>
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
#include "ThemeLoader.h"
#include "version.h"
#include <QSplitter>
#include <QTabWidget>
#include <QScrollArea>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QActionGroup>
#include <QIcon>
#include <QPainter>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include <QMessageBox>
#include <QScrollArea>
#include <QFrame>
namespace {

void showAboutDialog(QWidget* parent) {
  QString appName = QString("VSAFT3 %1").arg(VSAFT3_VERSION_STRING);
  QString fullName = QString("%1 - Groundwater Flow Analysis").arg(appName);
  QString text = QString("<h1>%1</h1>").arg(fullName);
  text += "<h2><p>     -By T.-C. Jim Yeh and Colleagues</p></h2>";
  text += "<h3><p>Web: <tt>tian.hwr.arizona.edu</tt><BR>Email: <tt>yeh@hwr.arizona.edu</tt></p>";
  text += "<p><BR>This Program uses <tt>Qt</tt><BR> https://qt-project.org/</p>";
  text += "<p>and <tt>VTK</tt><BR> https://vtk.org/</p></h3>";

  AboutDialog dlg(QString("About %1").arg(fullName), text, parent);
  dlg.exec();
}

} // namespace

// ============ Menu Creation ============

namespace {
constexpr int kToolbarGapSmall = 10;
constexpr int kToolbarGapMedium = 15;
constexpr int kToolbarGapLarge = 30;
constexpr int kPropertyComboMinWidth = 200;
constexpr int kPropertyComboMaxWidth = 350;

QIcon viewModeIcon(const QString& path) {
  QIcon icon(path);
  QPixmap checked(path);
  {
    QPainter painter(&checked);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(checked.rect(), QColor("#163b7a")); // dark blue on the tinted selected tile
  }
  icon.addPixmap(checked, QIcon::Normal, QIcon::On);
  return icon;
}
} // namespace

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

  const QIcon saveAsIcon = QIcon::fromTheme("document-save-as", QIcon(":/icons/Saveas.png"));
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
  auto* undoStack = pm.undoStack();
  actUndo_ = undoStack->createUndoAction(this, tr("&Undo"));
  disconnect(actUndo_, &QAction::triggered, undoStack, &QUndoStack::undo);
  connect(actUndo_, &QAction::triggered, this, [this, undoStack] {
    if (!undoStack->undo()) {
      QMessageBox::warning(this, tr("Undo Failed"), tr("Could not undo the edit."));
    }
  });
  actUndo_->setShortcut(QKeySequence::Undo);

  actRedo_ = undoStack->createRedoAction(this, tr("&Redo"));
  disconnect(actRedo_, &QAction::triggered, undoStack, &QUndoStack::redo);
  connect(actRedo_, &QAction::triggered, this, [this, undoStack] {
    if (!undoStack->redo()) {
      QMessageBox::warning(this, tr("Redo Failed"), tr("Could not redo the edit."));
    }
  });
  actRedo_->setShortcut(QKeySequence::Redo);
  editMenu->addAction(actUndo_);
  editMenu->addAction(actRedo_);
  editMenu->addSeparator();

  // Placeholder entries: they only show a status message
  const auto addStubAction = [this, editMenu](const char* icon, const char* text, const char* tip, const char* status) {
    auto act = editMenu->addAction(QIcon(icon), text);
    act->setStatusTip(tip);
    connect(act, &QAction::triggered, this, [this, status] { statusBar()->showMessage(status, 2000); });
  };
  addStubAction(":/icons/Boundary.png", "&Boundary Condition", "Edit boundary conditions", "Edit boundary conditions");
  addStubAction(":/icons/well.png", "&Well", "Edit wells", "Edit wells");
  addStubAction(":/icons/Pump.png", "&Pumping/Injection", "Edit pumping and injection", "Edit pumping/injection");
  addStubAction(":/icons/monitoring.png", "&Monitoring", "Edit monitoring points", "Edit monitoring points");
  addStubAction(":/icons/Observation.png", "&Observation", "Edit observation points", "Edit observation points");
  auto actHardData = editMenu->addAction(QIcon(":/icons/Hard.png"), "&Hard Data");
  actHardData->setStatusTip("Edit hard data");
  connect(actHardData, &QAction::triggered, this, [this] {
    if (!hardDataPanel_ || !Module::ProjectManager::instance().modelSettings().isInverse()) {
      statusBar()->showMessage("Hard data is used only by inverse models", 3000);
      return;
    }
    // The panel sits in a scroll area on a sidebar tab: show that tab, then scroll to the panel.
    for (QWidget* page = hardDataPanel_; page && page->parentWidget(); page = page->parentWidget()) {
      if (auto* tabs = qobject_cast<QTabWidget*>(page->parentWidget()->parentWidget())) {
        tabs->setCurrentWidget(page);
        break;
      }
    }
    for (QWidget* w = hardDataPanel_; w; w = w->parentWidget())
      if (auto* scroll = qobject_cast<QScrollArea*>(w)) scroll->ensureWidgetVisible(hardDataPanel_);
  });
  addStubAction(":/icons/Group.png", "&Group", "Edit group definition", "Edit group definition");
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
  connect(actResetView, &QAction::triggered, this, [this] {
    vtkView_->resetCamera();
    statusBar()->showMessage("Camera reset");
  });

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
  connect(actWireframe, &QAction::toggled, this, [this](const bool enabled) {
    statusBar()->showMessage(enabled ? "Wireframe enabled" : "Wireframe disabled", 2000);
  });

  actShowEdges_ = viewMenu->addAction("Show &Edges");
  actShowEdges_->setCheckable(true);
  actShowEdges_->setChecked(true);
  actShowEdges_->setStatusTip("Toggle edge visibility");
  connect(actShowEdges_, &QAction::toggled, this, [this](const bool enabled) {
    if (vtkView_) {
      vtkView_->onToggleCellBoundaries(enabled);
      statusBar()->showMessage(enabled ? "Edges shown" : "Edges hidden", 2000);
    }
  });

  viewMenu->addSeparator();

  // View submenu for standard views
  auto viewDirectionMenu = viewMenu->addMenu("Set &View");
  struct ViewEntry {
    const char* menuText;
    const char* name;
  };
  for (const auto& entry : {ViewEntry{"&Top", "Top"}, ViewEntry{"&Bottom", "Bottom"}, ViewEntry{"&Front", "Front"},
                            ViewEntry{"B&ack", "Back"}, ViewEntry{"&Left", "Left"}, ViewEntry{"&Right", "Right"}}) {
    viewDirectionMenu->addAction(entry.menuText, this, [this, name = entry.name] {
      statusBar()->showMessage(QString("View set to: %1").arg(name), 2000);
    });
  }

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

  // Each entry opens solver output in Tecplot; the path is resolved when the entry is clicked
  auto pickedFile = [this](const QString& title, const QString& macro) {
    return [this, title, macro] { tecplot_.plotPickedFile(this, title, macro); };
  };
  auto simulationFile = [this](const TecplotResults::Item& item) {
    return [this, item] { tecplot_.plotSimulationFile(this, item); };
  };

  // Forward submenu
  auto forwardMenu = resultMenu->addMenu("&Forward");
  forwardMenu->addAction("&State Variable Process (FwdObs-Stress.dat)", this,
                         pickedFile("Forward Observation Data File", TecplotResults::kStateVariableMacro));

  auto contourMenu = forwardMenu->addMenu("&3D");
  contourMenu->addAction("&Hydraulic Property Field", this,
                         [this] { tecplot_.plotPropertyField(this); });
  contourMenu->addAction("&State Variable Fields (Plot-Stress.dat)", this,
                         pickedFile("Forward State Data File", TecplotResults::kPropertyField.macro));

  // Inverse submenu
  auto inverseMenu = resultMenu->addMenu("&Inverse");

  auto estimateMenu = inverseMenu->addMenu("&Estimated Fields");
  estimateMenu->addAction("Saturated Hydraulic Conductivity (&Ks)", this,
                          simulationFile(TecplotResults::kConductivity));
  estimateMenu->addAction("Specific Storage (&Ss)", this, simulationFile(TecplotResults::kStorage));
  estimateMenu->addAction("&Mean Field", this, simulationFile(TecplotResults::kMean));
  estimateMenu->addAction("&Others (estimate.dat)", this, pickedFile("Estimate Data File", TecplotResults::kPropertyField.macro));

  auto performanceMenu = inverseMenu->addMenu("&Performance");
  auto scatterMenu = performanceMenu->addMenu("Scatter &Plot");
  scatterMenu->addAction("&Head", this, simulationFile(TecplotResults::kScatterHead));
  scatterMenu->addAction("&Drawdown", this, simulationFile(TecplotResults::kScatterDrawdown));
  scatterMenu->addAction("&Others (scatterplot.dat)", this, pickedFile("Scatter Plot Data File", TecplotResults::kScatterHead.macro));
  performanceMenu->addAction("Iteration &Process", this, simulationFile(TecplotResults::kCriteria));

  // --- Help Menu ---
  auto helpMenu = menuBar()->addMenu("&Help");

  helpMenu->addAction("&Tecplot Directory...", this, &MainWindow::onTecplotDirectory);

  auto actUserGuide = helpMenu->addAction("&User Guide");
  actUserGuide->setStatusTip("Open user guide documentation");
  connect(actUserGuide, &QAction::triggered, this, [this] { statusBar()->showMessage("Opening user guide...", 2000); });

  helpMenu->addSeparator();

  auto actAbout = helpMenu->addAction("&About...");
  actAbout->setStatusTip("About this application");
  connect(actAbout, &QAction::triggered, this, [this] { showAboutDialog(this); });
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

  // Toolbar copies of the File menu's Save and Save As. The menu actions hold the rule; the copies follow their enabled state.
  // Separate actions keep the toolbar tint off the menu icons.
  const auto mirrorEnabled = [](QAction* source, QAction* copy) {
    copy->setEnabled(source->isEnabled());
    QObject::connect(source, &QAction::changed, copy, [source, copy] { copy->setEnabled(source->isEnabled()); });
  };
  auto actToolSave = toolbar->addAction(QIcon(":/icons/Save.png"), "Save");
  actToolSave->setToolTip("Save current project");
  mirrorEnabled(actSave_, actToolSave);
  connect(actToolSave, &QAction::triggered, this, &MainWindow::onSaveProject);

  auto actToolSaveAs = toolbar->addAction(QIcon(":/icons/Saveas.png"), "Save As");
  actToolSaveAs->setToolTip("Save project under a new name");
  mirrorEnabled(actSaveAs_, actToolSaveAs);
  connect(actToolSaveAs, &QAction::triggered, this, &MainWindow::onSaveAsProject);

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
  spacer1->setFixedWidth(kToolbarGapSmall);
  toolbar->addWidget(spacer1);

  // Add undo/redo actions from the ProjectManager's undo stack
  toolbar->addAction(actUndo_);
  actUndo_->setIcon(QIcon(":/icons/Undo.png"));
  actUndo_->setToolTip("Undo last action");

  toolbar->addAction(actRedo_);
  actRedo_->setIcon(QIcon(":/icons/Redo.png"));
  actRedo_->setToolTip("Redo last undone action");

  // Add another spacer after undo/redo
  auto spacer2 = new QWidget(toolbar);
  spacer2->setFixedWidth(kToolbarGapLarge);
  toolbar->addWidget(spacer2);

  toolbar->addSeparator();
  // About action
  auto actAbout = toolbar->addAction(QIcon(":/icons/about.png"), "About");
  actAbout->setToolTip("About VSAFT3 application");
  connect(actAbout, &QAction::triggered, this, [this] { showAboutDialog(this); });

  // ========== NEW: View Mode Toggle ==========
  toolbar->addSeparator();

  // Add spacer widget for visual distance before view model controls
  auto spacer3 = new QWidget(toolbar);
  spacer3->setFixedWidth(kToolbarGapMedium);
  toolbar->addWidget(spacer3);

  auto* lblViewMode = new QLabel("View Mode:", this);
  toolbar->addWidget(lblViewMode);

  // View mode toggle button group
  auto* viewModeGroup = new QActionGroup(this);

  auto* actMaterialView = toolbar->addAction(viewModeIcon(":/icons/layers.png"), "Material View");
  actMaterialView->setCheckable(true);
  actMaterialView->setChecked(true);
  actMaterialView->setToolTip("Color cells by material");
  actMaterialView->setData("material");
  viewModeGroup->addAction(actMaterialView);

  actPropertyView_ = toolbar->addAction(viewModeIcon(":/icons/list.png"), "Property View");
  actPropertyView_->setCheckable(true);
  actPropertyView_->setToolTip("Color cells by hydraulic property");
  actPropertyView_->setData("property");
  viewModeGroup->addAction(actPropertyView_);

  Theme::setRole(toolbar->widgetForAction(actMaterialView), "viewMode");
  Theme::setRole(toolbar->widgetForAction(actPropertyView_), "viewMode");
  connect(viewModeGroup, &QActionGroup::triggered, this, &MainWindow::onViewModeChanged);

  // ========== NEW: Property Selection ComboBox ==========
  toolbar->addSeparator();

  auto* lblProperty = new QLabel("Property:", this);
  toolbar->addWidget(lblProperty);

  propertyCombo_ = new QComboBox(this);
  Theme::setRole(propertyCombo_, "viewProperty");

  propertyCombo_->setAccessibleName("View property");
  rebuildPropertyCombo();

  propertyCombo_->setEnabled(false); // Disabled in material view mode
  propertyCombo_->setMinimumWidth(kPropertyComboMinWidth); // wide enough for full property names
  propertyCombo_->setMaximumWidth(kPropertyComboMaxWidth);

  toolbar->addWidget(propertyCombo_);

  connect(propertyCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          &MainWindow::onPropertySelectionChanged);
}

// ============ View mode and property toolbar slots ============

// Item 0 is Material (not a HydroProperty); the rest are the catalogue's properties. Transport properties are
// listed only when the simulation has solute transport, the same rule as the material dialog.
void MainWindow::refreshSettingsConsumers() {
  if (hardDataPanel_) hardDataPanel_->updateVisibility();
  rebuildPropertyCombo();
  if (controlPanel_) controlPanel_->refreshInverseControl();
}

void MainWindow::rebuildPropertyCombo() {
  if (!propertyCombo_) return;
  constexpr int kMaterialItem = -1;
  const bool transport = Module::ProjectManager::instance().modelSettings().hasTransport();
  const QVariant previous = propertyCombo_->currentData();
  {
    const QSignalBlocker blocker(propertyCombo_);
    propertyCombo_->clear();
    propertyCombo_->addItem("Material", kMaterialItem);
    for (const auto property : Model::allHydroProperties()) {
      if (Model::isTransportProperty(property) && !transport) continue;
      const QString key = QString::fromStdString(Model::hydroPropertyToString(property));
      const QString name = QString::fromStdString(Model::getHydroPropertyDisplayName(property));
      propertyCombo_->addItem(key == name ? name : key + " - " + name, static_cast<int>(property));
    }
    const int restored = previous.isValid() ? propertyCombo_->findData(previous) : 0;
    propertyCombo_->setCurrentIndex(restored >= 0 ? restored : 0);
    if (restored < 0 && propertyCombo_->isEnabled()) propertyCombo_->setCurrentIndex(1);  // hidden property: first real one
  }
  if (previous.isValid() && propertyCombo_->currentData() != previous) {
    onPropertySelectionChanged(propertyCombo_->currentIndex());  // the view must follow a selection that changed
  }
}

void MainWindow::onViewModeChanged(QAction* action) const {
  QString mode = action->data().toString();

  if (mode == "material") {
    // Material view mode; the combo follows, picking a property switches back to Property view
    const QSignalBlocker blocker(propertyCombo_);
    propertyCombo_->setCurrentIndex(0);
    if (vtkView_) {
      vtkView_->setViewMode(VTKView::ViewMode::Material);
    }

    statusBar()->showMessage("Material View: Cells colored by material assignment");

  } else if (mode == "property") {
    // Property view mode
    if (propertyCombo_->currentIndex() == 0) {  // "Material" is not a property: start with the first real one
      const QSignalBlocker blocker(propertyCombo_);
      propertyCombo_->setCurrentIndex(1);
    }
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
  // Keep the toolbar mode buttons in step with the combo: item 0 is Material, the rest are properties.
  const bool material = index == 0;
  QAction* target = material ? actPropertyView_->actionGroup()->actions().first() : actPropertyView_;
  if (!target->isChecked()) {
    target->trigger(); // onViewModeChanged applies the mode
    statusBar()->showMessage(QString("Viewing: %1").arg(propertyCombo_->currentText()));
    return;
  }
  if (material) {
    return;
  }

  auto property = static_cast<Model::HydroProperty>(propertyCombo_->currentData().toInt());

  if (vtkView_) {
    vtkView_->setPropertyToVisualize(property);
  }

  statusBar()->showMessage(QString("Viewing: %1").arg(propertyCombo_->currentText()));
}

void MainWindow::showPropertyLegendDialog() {
  if (!vtkView_) {
    return;
  }

  // Create dialog on first use
  if (!propertyLegendDialog_) {
    propertyLegendDialog_ = new PropertyLegendDialog(this);

    connect(propertyLegendDialog_, &PropertyLegendDialog::settingsApplied, this,
            [this](const double minVal, const double maxVal, const int intervals, const bool logScale) {
              Q_UNUSED(intervals); // Not used yet, but available for future

              if (vtkView_) {
                auto property = static_cast<Model::HydroProperty>(propertyCombo_->currentData().toInt());
                vtkView_->setPropertyVisualizationRange(property, minVal, maxVal, logScale);

                statusBar()->showMessage(QString("Property range updated: %1 to %2 %3")
                                         .arg(minVal, 0, 'g', 4)
                                         .arg(maxVal, 0, 'g', 4)
                                         .arg(logScale ? "(log scale)" : ""),
                                         3000);
              }
            });
  }

  // Get current property info
  auto property = static_cast<Model::HydroProperty>(propertyCombo_->currentData().toInt());
  QString propertyName = QString::fromStdString(Model::getHydroPropertyDisplayName(property)); // ✅ FIX

  // Set dialog values
  propertyLegendDialog_->setPropertyInfo(propertyName, property, vtkView_->getCurrentPropertyMin(),
                                         vtkView_->getCurrentPropertyMax());

  propertyLegendDialog_->exec();
}

// ============ View mode and property toolbar slots ============





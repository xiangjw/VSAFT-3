#include "MainWindow.h" 
#include "VTKView.h"
#include "BCManagerPanel.h"
#include "MaterialsPanel.h"
#include "ViewPanel.h"  // ADD THIS LINE
#include "ResultsPanel.h"
#include "InfoPanel.h"
#include "LegendPanel.h"
#include "Types.h"
#include "AboutDialog.h"
#include "version.h"
#include "GridPanel.h"  // Add this include
#include "GridDialog.h"  // Add this include
#include "ProjectManager.h"
#include "SettingsPanel.h"  // Add this include
#include "InitialConditionPanel.h"  // Add include
#include "WellPanel.h"  // Add include
#include "StressPanel.h"  // Add include at top
#include "HardDataPanel.h"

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
#include <QFile>
#include <QTextStream>
#include <QApplication>
#include <QActionGroup>
#include <QSettings>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QStyle>          // Add this line
#include <QFileInfo>       // Add this too (for QFileInfo usage)
#include <QDir>            // Add this (for QDir usage)
#include <QComboBox>       // Add this (for QComboBox usage)
#include <QLabel>       
#include <QPushButton>       
#include <QGroupBox>       
    


    

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Set application info for QSettings
    setProgramInfo();
    
    // Initialize with default material
    materialDefs_.push_back(MaterialDef{});
    
    createMenus();
    createToolbar();
    createStatusBar();
    createLayout();
    
    // Read settings and apply saved theme
    readSettings();
}

void MainWindow::setProgramInfo() {
    QCoreApplication::setOrganizationName("Dr. Yeh");
    QCoreApplication::setOrganizationDomain("HWR-University of Arizona");
    QCoreApplication::setApplicationName("VSAFT3");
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

  auto actFacePick = toolsMenu->addAction(QIcon(":/icons/face.png"), "&Face Picking");
  actFacePick->setStatusTip("Enable face picking mode");
  connect(actFacePick, &QAction::triggered, this, [this] {
    vtkView_->enableFacePicking();
    statusBar()->showMessage("Face picking (Shift=add, Ctrl=remove)");
  });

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

  toolsMenu->addSeparator();

  auto faceGroupMenu = toolsMenu->addMenu("Select Face &Groups");
  faceGroupMenu->addAction("Select &Top Faces", this, [this] { vtkView_->onSelectFaceGroup(FaceGroup::Top); });
  faceGroupMenu->addAction("Select &Bottom Faces", this, [this] { vtkView_->onSelectFaceGroup(FaceGroup::Bottom); });
  faceGroupMenu->addAction("Select &Xmin Faces", this, [this] { vtkView_->onSelectFaceGroup(FaceGroup::XMin); });
  faceGroupMenu->addAction("Select X&max Faces", this, [this] { vtkView_->onSelectFaceGroup(FaceGroup::XMax); });
  faceGroupMenu->addAction("Select &Ymin Faces", this, [this] { vtkView_->onSelectFaceGroup(FaceGroup::YMin); });
  faceGroupMenu->addAction("Select Y&max Faces", this, [this] { vtkView_->onSelectFaceGroup(FaceGroup::YMax); });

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

void MainWindow::createToolbar() {
  auto toolbar = addToolBar("Main Toolbar");
  toolbar->setObjectName("MainToolBar");
  toolbar->setMovable(true);
  toolbar->setFloatable(true);

  // Add key actions to toolbar
  auto actNew = toolbar->addAction(QIcon(":/icons/New.png"), "New");
  connect(actNew, &QAction::triggered, this, &MainWindow::onNewProject);

  auto actOpen = toolbar->addAction(QIcon(":/icons/Open.png"), "Open");
  connect(actOpen, &QAction::triggered, this, &MainWindow::onOpenProject);

  auto actSave = toolbar->addAction(QIcon(":/icons/Save.png"), "Save");
  connect(actSave, &QAction::triggered, this, &MainWindow::onSaveProject);

  toolbar->addSeparator();

  auto actBC = toolbar->addAction(QIcon(":/icons/Boundary.png"), "Boundary");
  connect(actBC, &QAction::triggered, this, &MainWindow::onEditBoundary);

  toolbar->addSeparator();

  auto actRun = toolbar->addAction(QIcon(":/icons/Run.png"), "Run");
  connect(actRun, &QAction::triggered, this, &MainWindow::onRunSimulation);
}

void MainWindow::createStatusBar() {
  statusBar()->showMessage("Ready");
}

void MainWindow::createLayout() {
  // Create central splitter
  auto splitter = new QSplitter(Qt::Horizontal, this);

  // ========== LEFT PANEL: Input Tabs ==========
  auto leftTabs = new QTabWidget(splitter);
  leftTabs->setMaximumWidth(300);
  leftTabs->setMinimumWidth(250);

  // General Tab: Grid operations + Settings
  auto generalWidget = new QWidget(leftTabs);
  auto generalLayout = new QVBoxLayout(generalWidget);
  generalLayout->setContentsMargins(0, 0, 0, 0);
  
  gridPanel_ = new GridPanel(generalWidget);
  settingsPanel_ = new SettingsPanel(generalWidget);  // ADD THIS
  
  generalLayout->addWidget(gridPanel_);
  generalLayout->addWidget(settingsPanel_);  // ADD THIS
  generalLayout->addStretch();
  
  // Setting Tab: Contains sub-tabs for Materials, BC, Time Steps, Initial Conditions, Wells, Stress
  auto settingTabs = new QTabWidget(leftTabs);
  materialsPanel_ = new MaterialsPanel(&materialDefs_, settingTabs);
  bcPanel_ = new BCManagerPanel(settingTabs);
  resultsPanel_ = new ResultsPanel(settingTabs);
  initialConditionPanel_ = new InitialConditionPanel(settingTabs);  // ADD THIS
  wellPanel_ = new WellPanel(settingTabs);  // ADD THIS
    
  settingTabs->addTab(materialsPanel_, "Materials");
  settingTabs->addTab(bcPanel_, "Boundary Conditions");
  settingTabs->addTab(resultsPanel_, "Time Steps");
  settingTabs->addTab(initialConditionPanel_, "Initial Conditions");  // ADD THIS
  settingTabs->addTab(wellPanel_, "Wells");  // ADD THIS
  settingTabs->addTab(new StressPanel(settingTabs), "Stress Periods");  // ADD THIS
  settingTabs->addTab(new HardDataPanel(settingTabs), "Hard Data");  // ADD THIS

  // Add main tabs
  leftTabs->addTab(generalWidget, "General");
  leftTabs->addTab(settingTabs, "Setting");

  // ========== CENTER: VTK View ==========
  vtkView_ = new VTKView(&materialDefs_, splitter);

  // ========== RIGHT SIDE: View Controls + Legends ==========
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
      vtkView_->onAssignMaterialToSelection(materialId);
  });
  materialAssignLayout->addWidget(btnAssignMat);
  
  rightLayout->addWidget(materialAssignGroup);

  // BC Assignment Section (quick assign)
  auto bcAssignGroup = new QGroupBox("Assign BC", rightWidget);
  auto bcAssignLayout = new QVBoxLayout(bcAssignGroup);
  
  auto bcLabel = new QLabel("Select BC then click faces:", rightWidget);
  bcLabel->setStyleSheet("QLabel { font-size: 8pt; color: #666; }");
  bcAssignLayout->addWidget(bcLabel);
  
  bcCombo_ = new QComboBox(rightWidget);
  bcCombo_->setToolTip("Choose boundary condition to assign");
  bcAssignLayout->addWidget(bcCombo_);
  
  auto btnAssignBC = new QPushButton("Assign to Selected", rightWidget);
  btnAssignBC->setToolTip("Apply BC to selected faces");
  connect(btnAssignBC, &QPushButton::clicked, this, [this]() {
      // TODO: Implement BC assignment
      statusBar()->showMessage("BC assignment coming soon", 2000);
  });
  bcAssignLayout->addWidget(btnAssignBC);
  
  rightLayout->addWidget(bcAssignGroup);

  // Legends
  legendPanel_ = new LegendPanel(rightWidget);
  rightLayout->addWidget(legendPanel_);
  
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
  sizes << 280 << 1400 << 280;
  splitter->setSizes(sizes);

  setCentralWidget(splitter);

  // Info dock
  infoPanel_ = new InfoPanel(this);
  auto infoDock = new QDockWidget("Info", this);
  infoDock->setWidget(infoPanel_);
  addDockWidget(Qt::BottomDockWidgetArea, infoDock);

  // Connect ViewPanel signals
  connect(viewPanel_, &ViewPanel::signalDefaultView, this, [this]() {
      // First reset camera (zoom extent)
      vtkView_->resetCamera();
      
      // Then explicitly set to Top view - THIS WAS MISSING!
      vtkView_->setView(ViewDirection::Top);
      
      statusBar()->showMessage("Default view: Zoom extent, view from top", 2000);
  });
  
  connect(viewPanel_, &ViewPanel::signalSetView, this, [this](ViewDirection dir) {
      vtkView_->setView(dir);
      const char* viewNames[] = {"Top", "Bottom", "Front", "Back", "Left", "Right"};
      statusBar()->showMessage(QString("View set to: %1").arg(viewNames[static_cast<int>(dir)]), 2000);
  });
  
  connect(viewPanel_, &ViewPanel::signalEnableFacePicking, vtkView_, &VTKView::enableFacePicking);
  connect(viewPanel_, &ViewPanel::signalEnableNodePicking, vtkView_, &VTKView::enableNodePicking);
  connect(viewPanel_, &ViewPanel::signalEnableCellPicking, vtkView_, &VTKView::enableCellPicking);
  connect(viewPanel_, &ViewPanel::signalSelectFaceGroup, vtkView_, &VTKView::onSelectFaceGroup);
  connect(viewPanel_, &ViewPanel::signalClearSelection, vtkView_, &VTKView::onClearCellSelection);
  connect(viewPanel_, &ViewPanel::signalToggleCellBoundaries, vtkView_, &VTKView::onToggleCellBoundaries);
  connect(viewPanel_, &ViewPanel::signalClipEnabled, vtkView_, &VTKView::onClipEnabled);

  // Initialize combos
  legendPanel_->setMaterials(materialDefs_);
  for (const auto& mat : materialDefs_) {
      materialCombo_->addItem(mat.name, static_cast<int>(mat.id));  // FIXED: Cast explicitly
  }

  // Update material combo when materials change
  connect(materialsPanel_, &MaterialsPanel::signalMaterialsModified, this, [this]() {
      legendPanel_->setMaterials(materialDefs_);
      vtkView_->onMaterialsModified();
      
      // Update material combo
      materialCombo_->clear();
      for (const auto& mat : materialDefs_) {
          materialCombo_->addItem(mat.name, static_cast<int>(mat.id));  // FIXED: Cast explicitly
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
              

              QString materialName = "Unknown";
              for (const auto& mat : materialDefs_) {
                  if (mat.id == materialId) {
                      materialName = mat.name;
                      break;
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
}

void MainWindow::readSettings() {
    QSettings settings(QCoreApplication::organizationName(), 
                      QCoreApplication::applicationName());
    
    // Restore window geometry
    settings.beginGroup("Geometry");
    resize(settings.value("Window Size", QSize(1920, 1080)).toSize());
    move(settings.value("Window Position", QPoint(200, 200)).toPoint());
    bool isMax = settings.value("Window Maximized", false).toBool();
    settings.endGroup();
    
    if (isMax) {
        setWindowState(Qt::WindowActive | Qt::WindowMaximized);
    }
    
    // Restore last project
    settings.beginGroup("Project");
    currentFile_ = settings.value("last project", QString()).toString();
    settings.endGroup();
    
    // Restore TecPlot directory
    settings.beginGroup("TecPlot");
    tecPlotDir_ = settings.value("TecPlot Directory", QString()).toString();
    settings.endGroup();
    
    // Restore and apply theme
    settings.beginGroup("Theme");
    QString savedTheme = settings.value("current theme", "default").toString();
    settings.endGroup();
    
    // Apply the saved theme
    applyTheme(savedTheme);
    
    // Update theme menu checkmarks
    actThemeDefault_->setChecked(savedTheme == "default");
    actThemeDark_->setChecked(savedTheme == "dark");
    actThemeBlue_->setChecked(savedTheme == "blue");
    
    statusBar()->showMessage("Settings loaded", 2000);
}

void MainWindow::writeSettings() {
    QSettings settings(QCoreApplication::organizationName(), 
                      QCoreApplication::applicationName());
    
    // Save window geometry
    settings.beginGroup("Geometry");
    if (!isMinimized()) {
        QPoint p = pos();
        if (isMaximized()) {
            p = QPoint(std::max(0, p.x()), std::max(0, p.y()));
        }
        settings.setValue("Window Position", p);
        settings.setValue("Window Size", size());
        settings.setValue("Window Maximized", isMaximized());
    }
    settings.endGroup();
    
    // Save last project
    settings.beginGroup("Project");
    settings.setValue("last project", currentFile_);
    settings.endGroup();
    
    // Save TecPlot directory
    settings.beginGroup("TecPlot");
    settings.setValue("TecPlot Directory", tecPlotDir_);
    settings.endGroup();
    
    // Save current theme
    settings.beginGroup("Theme");
    settings.setValue("current theme", currentTheme_);
    settings.endGroup();
    
    settings.sync();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    // Check if there are unsaved changes
    if (isDirty_) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, 
            "VSAFT3",
            "The project has been modified.\nDo you want to save your changes?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
        );
        
        if (reply == QMessageBox::Save) {
            onSaveProject();
            writeSettings();
            event->accept();
        } else if (reply == QMessageBox::Discard) {
            writeSettings();
            event->accept();
        } else {
            event->ignore();
            return;
        }
    } else {
        writeSettings();
        event->accept();
    }
}

// Theme menu handlers
void MainWindow::onThemeDefault() {
    applyTheme("default");
    writeSettings();  // Save immediately
    statusBar()->showMessage("Default theme applied", 2000);
}

void MainWindow::onThemeDark() {
    applyTheme("dark");
    writeSettings();  // Save immediately
    statusBar()->showMessage("Dark theme applied", 2000);
}

void MainWindow::onThemeBlue() {
    applyTheme("blue");
    writeSettings();  // Save immediately
    statusBar()->showMessage("Blue theme applied", 2000);
}

void MainWindow::applyTheme(const QString& themeName) {
    currentTheme_ = themeName;
    
    QString qssFile;
    if (themeName == "default") {
        qssFile = ":/styles/default.qss";
    } else if (themeName == "dark") {
        qssFile = ":/styles/dark.qss";  // Changed from Dark-Orange.qss
    } else if (themeName == "blue") {
        qssFile = ":/styles/blue.qss";  // Changed from Style_Blue.qss
    }
    
    if (!qssFile.isEmpty()) {
        loadStyleSheet(qssFile);
    }
}

void MainWindow::loadStyleSheet(const QString& resourcePath) {
    QFile file(resourcePath);
    
    if (!file.exists()) {
        statusBar()->showMessage(QString("Theme file not found: %1 - Using default theme").arg(resourcePath), 3000);
        // Fall back to no stylesheet
        qApp->setStyleSheet("");
        return;
    }
    
    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        QMessageBox::warning(this, "Theme Error",
            QString("Could not load theme file: %1\n%2").arg(resourcePath, file.errorString()));
        statusBar()->showMessage("Failed to load theme - using default", 3000);
        qApp->setStyleSheet("");
        return;
    }
    
    QTextStream stream(&file);
    QString styleSheet = stream.readAll();
    file.close();
    
    // Apply to the entire application
    qApp->setStyleSheet(styleSheet);
    
    // Force style refresh
    if (qApp->style()) {
        qApp->style()->unpolish(qApp);
        qApp->style()->polish(qApp);
    }
}

// File menu handlers
void MainWindow::onNewProject() {
    // Check for unsaved changes
    if (isDirty_) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, 
            "VSAFT3",
            "The current project has unsaved changes.\nDo you want to save before creating a new project?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
        );
        
        if (reply == QMessageBox::Save) {
            onSaveProject();
        } else if (reply == QMessageBox::Cancel) {
            return;
        }
    }
    
    // Clear current project
    currentFile_.clear();
    isDirty_ = false;
    
    // Create new project and show grid dialog
    showNewGridDialog();
}

void MainWindow::onOpenProject() {
    // Check for unsaved changes
    if (isDirty_) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, 
            "VSAFT3",
            "The current project has unsaved changes.\nDo you want to save before opening another project?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
        );
        
        if (reply == QMessageBox::Save) {
            onSaveProject();
        } else if (reply == QMessageBox::Cancel) {
            return;
        }
    }
    
    QString fileName = QFileDialog::getOpenFileName(
        this, 
        "Open Project", 
        currentFile_.isEmpty() ? QDir::currentPath() : QFileInfo(currentFile_).absolutePath(),
        "VSAFT Project (*.vsp);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty()) {
        currentFile_ = fileName;
        isDirty_ = false;
        writeSettings();  // Save the new current file
        statusBar()->showMessage("Project opened: " + fileName, 2000);
    }
}

void MainWindow::onSaveProject() {
    if (currentFile_.isEmpty()) {
        onSaveAsProject();
        return;
    }
    
    // TODO: Implement actual save logic
    isDirty_ = false;
    writeSettings();
    statusBar()->showMessage("Project saved", 2000);
}

void MainWindow::onSaveAsProject() {
    QString fileName = QFileDialog::getSaveFileName(
        this, 
        "Save Project As", 
        currentFile_.isEmpty() ? QDir::currentPath() : currentFile_,
        "VSAFT Project (*.vsp);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty()) {
        currentFile_ = fileName;
        isDirty_ = false;
        writeSettings();  // Save the new current file
        statusBar()->showMessage("Project saved as: " + fileName, 2000);
    }
}

void MainWindow::showNewGridDialog() {
    GridDialog dialog(this);
    
    if (dialog.exec() == QDialog::Accepted) {
        if (dialog.getGridType() == GridDialog::Uniform) {
            // Build uniform grid
            vtkView_->buildGrid(
                dialog.getNX(), dialog.getNY(), dialog.getNZ(),
                dialog.getDX(), dialog.getDY(), dialog.getDZ()
            );
        } else if (dialog.getGridType() == GridDialog::Variable) {
            // Build variable grid
            // TODO: Implement variable grid in VTKView
            QMessageBox::information(this, "Variable Grid",
                "Variable grid support coming soon!");
            return;
        }
        
        // Update legend panel with current materials
        legendPanel_->setMaterials(materialDefs_);
        
        // Enable save actions when we have a grid
        actSave_->setEnabled(true);
        actSaveAs_->setEnabled(true);
        actRun_->setEnabled(true);
        
        statusBar()->showMessage("Grid created");
    }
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

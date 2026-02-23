#include "MainWindow.h"
#include "ProjectManager.h"
#include "StressPanel.h"
#include "VTKView.h"
#include "LegendPanel.h"
#include "ViewPanel.h"
#include "StressData.h"
#include "WellData.h"
#include "Stress.h"
#include "GridPanel.h"
#include "MaterialsPanel.h"
#include "BCManagerPanel.h"
#include "SettingsPanel.h"
#include "ControlPanel.h"
#include <QSettings>
#include <QCloseEvent>
#include <QMessageBox>
#include <QCoreApplication>
#include <QTextStream>
#include <QApplication>
#include <QStyle>
#include <QStatusBar>
#include <QDataStream>
#include <QDir>
#include <QComboBox>
#include <QVector3D>

MainWindow::~MainWindow() {
  if (vtkView_) {
    disconnect(vtkView_, nullptr, this, nullptr);
  }
}

MainWindow::MainWindow(QWidget* parent)
  : QMainWindow(parent) {

  createMenus();
  createToolbar();
  createStatusBar();
  createLayout();
  // INITIALIZE material combo box and legend with default materials
  updateMaterialComboBox();
  updateMaterialLegend();

  readSettings();
  updateMenuState();
  updateSaveState();
  updateRecentFileActions();
  setCurrentFile(QString());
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

  // Restore last project - don't auto-load, just remember the path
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
  if (actThemeDefault_)
    actThemeDefault_->setChecked(savedTheme == "default");
  if (actThemeDark_)
    actThemeDark_->setChecked(savedTheme == "dark");
  if (actThemeBlue_)
    actThemeBlue_->setChecked(savedTheme == "blue");

  // Update recent files menu
  updateRecentFileActions();

  statusBar()->showMessage("Settings loaded", 2000);
}

void MainWindow::writeSettings() const {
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

bool MainWindow::checkDirty() {
  if (!isDirty_) {
    return true;
  }

  QMessageBox::StandardButton reply = QMessageBox::warning(
      this,
      "VSAFT3",
      "The project has been modified.\nDo you want to save your changes?",
      QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
      );

  switch (reply) {
    case QMessageBox::Save:
      onSaveProject();
      return !isDirty_; // Return true if save succeeded
    case QMessageBox::Cancel:
      return false;
    default:
      return true;
  }
}

void MainWindow::closeEvent(QCloseEvent* event) {
  if (checkDirty()) {
    writeSettings();
    event->accept();
  } else {
    event->ignore();
  }
}

void MainWindow::setDirty(const bool dirty) {
  if (isDirty_ != dirty) {
    isDirty_ = dirty;
    updateMenuState();
  }
}

void MainWindow::updateMenuState() const {
  if (actSave_) {
    actSave_->setEnabled(isDirty_ && !currentFile_.isEmpty());
  }
}

void MainWindow::updateSaveState() const {
  // Enable Save As and Run if we have a grid
  auto& gridData = Module::ProjectManager::instance().gridData();
  bool hasGrid = gridData.nx() > 0 && gridData.ny() > 0 && gridData.nz() > 0;

  if (actSaveAs_) {
    actSaveAs_->setEnabled(hasGrid);
  }

  if (actRun_) {
    actRun_->setEnabled(hasGrid);
  }
}

void MainWindow::setCurrentFile(const QString& fileName) {
  currentFile_ = fileName.trimmed();

  // Sync filename with ProjectManager
  Module::ProjectManager::instance().setProjectFilename(currentFile_.toStdString());

  // Update window title
  QString title = "VSAFT3";
  if (!currentFile_.isEmpty()) {
    title += " - " + strippedName(currentFile_);
  } else {
    title += " - untitled";
  }
  setWindowTitle(title);

  // Update recent files list if we have a file
  if (!currentFile_.isEmpty()) {
    QSettings settings(QCoreApplication::organizationName(),
                       QCoreApplication::applicationName());
    settings.beginGroup("Files");
    QStringList files = settings.value("recentFileList").toStringList();
    files.removeAll(currentFile_);
    files.prepend(currentFile_);
    while (files.size() > MaxRecentFiles) {
      files.removeLast();
    }
    settings.setValue("recentFileList", files);
    settings.endGroup();

    updateRecentFileActions();
  }

  updateSaveState();
}

void MainWindow::updateRecentFileActions() const {
  QSettings settings(QCoreApplication::organizationName(),
                     QCoreApplication::applicationName());
  settings.beginGroup("Files");
  QStringList files = settings.value("recentFileList").toStringList();
  settings.endGroup();

  int numRecentFiles = qMin(files.size(), static_cast<int>(MaxRecentFiles));

  for (int i = 0; i < numRecentFiles; ++i) {
    QString text = tr("&%1 %2").arg(i + 1).arg(strippedName(files[i]));
    recentFileActs_[i]->setText(text);
    recentFileActs_[i]->setData(files[i]);
    recentFileActs_[i]->setVisible(true);
  }

  for (int j = numRecentFiles; j < MaxRecentFiles; ++j) {
    recentFileActs_[j]->setVisible(false);
  }

  if (separatorAct_) {
    separatorAct_->setVisible(numRecentFiles > 0);
  }
}

QString MainWindow::strippedName(const QString& fullFileName) {
  QStringView view(fullFileName);

  // Find last directory separator
  int lastSlash = qMax(view.lastIndexOf('/'), view.lastIndexOf('\\'));

  if (lastSlash >= 0) {
    // Return substring after last separator (creates QString only once)
    return view.mid(lastSlash + 1).toString();
  }

  return fullFileName; // No path separators found
}

QString MainWindow::addExtension(const QString& fileName, const QString& nameFilter) {
  QFileInfo info(fileName);
  if (info.exists()) {
    return fileName;
  }

  if (info.fileName().indexOf('.') >= 0) {
    return fileName;
  }

  // Extract default extension from nameFilter
  // Example: "VSAFT Project (*.vsp)" -> "vsp"
  QString ext(nameFilter);
  int lp = ext.indexOf('(');
  if (lp >= 0) {
    ext = ext.mid(lp + 1);
    int rp = ext.indexOf(')');
    if (rp >= 0) {
      ext = ext.left(rp);
    }
  }

  ext = ext.split(" ", Qt::SkipEmptyParts).value(0);
  ext = ext.split(",", Qt::SkipEmptyParts).value(0);

  int per = ext.indexOf('.');
  if (per >= 0) {
    ext = ext.mid(per + 1);
  }

  // If ext contains wildcard, skip
  if (ext.indexOf('*') >= 0 || ext.indexOf('?') >= 0) {
    return fileName;
  }

  return fileName + "." + ext;
}

bool MainWindow::loadFile(const QString& fileName) {
  try {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    statusBar()->showMessage("Loading project...");

    QFile file(fileName);
    if (!file.open(QFile::ReadOnly)) {
      QApplication::restoreOverrideCursor();
      QMessageBox::warning(this, "VSAFT3",
                           QString("Failed to open file %1.\n%2")
                           .arg(QDir::toNativeSeparators(fileName), file.errorString()));
      return false;
    }

    QDataStream ds(&file);

    quint32 magic;
    ds >> magic;
    if (magic != 0x56534654) {
      QApplication::restoreOverrideCursor();
      QMessageBox::warning(this, "VSAFT3",
                           "Invalid file format. This is not a valid VSAFT3 project file.");
      file.close();
      return false;
    }

    quint16 version;
    ds >> version;
    if (version < 2) {
      QApplication::restoreOverrideCursor();
      QMessageBox::warning(this, "VSAFT3",
                           "This file was saved with an older format and cannot be opened.");
      file.close();
      return false;
    }

    quint64 viewStateOffset;
    ds >> viewStateOffset;

    auto& pm = Module::ProjectManager::instance();
    if (!pm.readFromStream(ds)) {
      QApplication::restoreOverrideCursor();
      QMessageBox::critical(this, "VSAFT3", "Failed to load project data.");
      file.close();
      return false;
    }
    pm.setProjectFilename(fileName.toStdString());

    // Read view state
    qint32 viewDir = static_cast<qint32>(ViewDirection::Top);
    qint32 minLayer = 1, maxLayer = 1;
    quint8 showEdges = 0;
    QVector3D camPos, focalPt, viewUp(0.0f, 0.0f, 1.0f);
    double camDistance = 1.0;
    QMap<int, bool> matVis, bcVis;
    QMap<QString, bool> wellTypeVis;

    if (viewStateOffset > 0 && file.seek(static_cast<qint64>(viewStateOffset))) {
      quint32 viewMagic;
      ds >> viewMagic;
      if (viewMagic == 0x56534656) {
        ds >> viewDir >> minLayer >> maxLayer >> showEdges;
        ds >> camPos >> focalPt >> viewUp >> camDistance;
        if (!ds.atEnd()) {
          ds >> matVis >> bcVis >> wellTypeVis;
        }
      }
    }

    file.close();

    // Rebuild VTK grid
    auto& gridData = pm.gridData();
    if (gridData.isInitialized() && vtkView_) {
      const auto& xs = gridData.xSpacing();
      const auto& ys = gridData.ySpacing();
      const auto& zs = gridData.zSpacing();
      double dx = xs.empty() ? 1.0 : xs[0];
      double dy = ys.empty() ? 1.0 : ys[0];
      double dz = zs.empty() ? 1.0 : zs[0];
      vtkView_->buildGrid(gridData.nx(), gridData.ny(), gridData.nz(), dx, dy, dz);
    }

    // Restore view state
    if (viewPanel_) {
      viewPanel_->setViewDirection(static_cast<ViewDirection>(viewDir));
      viewPanel_->setLayerRange(minLayer, maxLayer);
      viewPanel_->setShowCellBoundaries(showEdges != 0);
      viewPanel_->updateLayerRange(maxLayer);
    }
    if (vtkView_) {
      vtkView_->setView(static_cast<ViewDirection>(viewDir));
      vtkView_->setVisibleLayerRange(minLayer, maxLayer);
      vtkView_->onToggleCellBoundaries(showEdges != 0);
      if (camDistance > 0.0) {
        vtkView_->setCameraProperties(camPos, focalPt, viewUp, camDistance);
      }
    }

    // Restore current stress selection
    auto& stressData = pm.stressData();
    int currentStressId = stressData.getCurrentStressId();
    if (currentStressId >= 0) {
      onCurrentStressChanged(currentStressId);
    } else if (stressData.getStressCount() > 0) {
      int firstId = stressData.getAllStresses()[0].id;
      stressData.setCurrentStress(firstId);
      onCurrentStressChanged(firstId);
    }

    // Update all UI panels
    updateMaterialComboBox();
    updateMaterialLegend();
    updateBCLegend();
    updateBCComboBox();

    if (gridPanel_) {
      gridPanel_->updateGridInfo();
    }
    if (legendPanel_) {
      if (!matVis.isEmpty())
        legendPanel_->setMaterialVisibilityStates(matVis);
      if (!bcVis.isEmpty())
        legendPanel_->setBCVisibilityStates(bcVis);
      if (!wellTypeVis.isEmpty())
        legendPanel_->setWellTypeVisibilityStates(wellTypeVis);
    }
    if (materialsPanel_) {
      materialsPanel_->updateMaterialsList();
      materialsPanel_->updateMaterialUsage(pm.materialData().getAllCellAssignments());
    }
    if (bcPanel_) {
      if (const Model::Stress* currentStress = stressData.getCurrentStress()) {
        bcPanel_->updateBCUsage(currentStress->nodeBCAssignments);
      }
      bcPanel_->refreshBCList();
    }
    if (settingsPanel_) {
      settingsPanel_->loadSettings();
    }
    if (controlPanel_) {
      controlPanel_->refreshWells(); // repopulate well table after project load
    }
    if (vtkView_) {
      vtkView_->updateGrid();
    }

    QApplication::restoreOverrideCursor();
    updateSaveState(); // enable actRun_ / actSaveAs_ if grid was loaded
    setDirty(false);
    statusBar()->showMessage("Project loaded", 2000);
    return true;
  } catch (const std::exception& e) {
    QApplication::restoreOverrideCursor();
    QMessageBox::critical(this, "Error Loading Project",
                          QString("Failed to load project:\n%1").arg(e.what()));
    return false;
  }
}

bool MainWindow::saveFile(const QString& fileName) {
  try {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    statusBar()->showMessage("Saving project...");

    QFile file(fileName);
    if (!file.open(QFile::WriteOnly)) {
      QApplication::restoreOverrideCursor();
      QMessageBox::warning(this, "VSAFT3",
                           tr("Cannot write file %1:\n%2.")
                           .arg(QDir::toNativeSeparators(fileName), file.errorString()));
      return false;
    }

    QDataStream ds(&file);

    // Header: magic + version
    quint32 magic = 0x56534654;
    quint16 version = 2;
    ds << magic << version;

    // Write placeholder for view state byte offset (will be patched after project data)
    qint64 offsetPlaceholderPos = file.pos();
    quint64 viewStateOffset = 0;
    ds << viewStateOffset;

    // Write all project data
    Module::ProjectManager::instance().writeToStream(ds);
    Module::ProjectManager::instance().setProjectFilename(fileName.toStdString());

    // Patch the view state offset with the current position
    viewStateOffset = static_cast<quint64>(file.pos());
    file.seek(offsetPlaceholderPos);
    ds << viewStateOffset;
    file.seek(static_cast<qint64>(viewStateOffset));

    // Write view state block
    quint32 viewMagic = 0x56534656; // "VSFV"
    ds << viewMagic;

    qint32 viewDir = static_cast<qint32>(vtkView_
                                           ? vtkView_->getCurrentViewDirection()
                                           : ViewDirection::Top);
    qint32 minLayer = viewPanel_ ? viewPanel_->getMinLayer() : 1;
    qint32 maxLayer = viewPanel_ ? viewPanel_->getMaxLayer() : 1;
    quint8 showEdges = viewPanel_ ? (viewPanel_->getShowCellBoundaries() ? 1 : 0) : 0;
    ds << viewDir << minLayer << maxLayer << showEdges;

    QVector3D camPos, focalPt, viewUp(0.0f, 0.0f, 1.0f);
    double camDistance = 1.0;
    if (vtkView_) {
      vtkView_->getCameraProperties(camPos, focalPt, viewUp, camDistance);
    }
    ds << camPos << focalPt << viewUp << camDistance;

    QMap<int, bool> matVis, bcVis;
    QMap<QString, bool> wellTypeVis;
    if (legendPanel_) {
      matVis = legendPanel_->getMaterialVisibilityStates();
      bcVis = legendPanel_->getBCVisibilityStates();
      wellTypeVis = legendPanel_->getWellTypeVisibilityStates();
    }
    ds << matVis << bcVis << wellTypeVis;

    file.close();

    QApplication::restoreOverrideCursor();
    statusBar()->showMessage("Project saved", 2000);
    return true;
  } catch (const std::exception& e) {
    QApplication::restoreOverrideCursor();
    QMessageBox::critical(this, "Error Saving Project",
                          QString("Failed to save project:\n%1").arg(e.what()));
    return false;
  }
}

void MainWindow::applyTheme(const QString& themeName) {
  currentTheme_ = themeName;

  QString qssFile;
  if (themeName == "default") {
    qssFile = ":/styles/default.qss";
  } else if (themeName == "dark") {
    qssFile = ":/styles/dark.qss";
  } else if (themeName == "blue") {
    qssFile = ":/styles/blue.qss";
  }

  if (!qssFile.isEmpty()) {
    loadStyleSheet(qssFile);
  }
}

void MainWindow::loadStyleSheet(const QString& resourcePath) {
  QFile file(resourcePath);

  if (!file.exists()) {
    statusBar()->showMessage(QString("Theme file not found: %1 - Using default theme").arg(resourcePath), 3000);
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

  qApp->setStyleSheet(styleSheet);

  if (qApp->style()) {
    qApp->style()->unpolish(qApp);
    qApp->style()->polish(qApp);
  }
}


void MainWindow::onCurrentStressChanged(const int stressId) const {
  Q_UNUSED(stressId);

  // ✅ ADD THIS: Update BC node visualization when stress changes
  if (vtkView_) {
    vtkView_->onCurrentStressChanged();
  }

  // Update well counts in legend
  updateWellLegendCounts();

  // Update well visualization in VTK view
  if (vtkView_) {
    vtkView_->updateWellsVisualization();
  }

  // ✅ ADD THIS: Show current stress name in status bar
  auto& stressData = Module::ProjectManager::instance().stressData();

  if (const Model::Stress* currentStress = stressData.getCurrentStress()) {
    statusBar()->showMessage(QString("Current stress: %1").arg(QString::fromStdString(currentStress->name)), 3000);
  }
}

void MainWindow::updateWellLegendCounts() const {
  auto& wellData = Module::ProjectManager::instance().wellData();
  auto& stressData = Module::ProjectManager::instance().stressData();

  const auto& allWells = wellData.getAllWells();
  const Model::Stress* currentStress = stressData.getCurrentStress();

  int notAssigned = 0; // ✅ Wells NOT in stress OR inactive
  int pumpingOnly = 0; // ✅ Active + pumping only
  int monitoringOnly = 0; // ✅ Active + monitoring only
  int both = 0; // ✅ Active + both pumping and monitoring

  if (!currentStress) {
    // NO STRESS SELECTED - all wells are "not assigned"
    notAssigned = static_cast<int>(allWells.size());
  } else {
    // Has active stress - count based on assignments
    for (const auto& well : allWells) {
      const auto* assignment = currentStress->getWellAssignment(well.id());

      // ✅ NOT ASSIGNED if:
      // 1. Well not in stress's wellAssignments map, OR
      // 2. Well is in map but NOT active (inactive = user keeping data for later)
      if (!assignment || !assignment->isActive()) {
        notAssigned++;
        continue;
      }

      // ✅ ASSIGNED = Well is ACTIVE AND has pumping/monitoring data
      bool hasPumping = assignment->hasPumping();
      bool hasMonitoring = assignment->isMonitoring();

      if (hasPumping && hasMonitoring) {
        both++;
      } else if (hasPumping) {
        pumpingOnly++;
      } else if (hasMonitoring) {
        monitoringOnly++;
      } else {
        // ✅ Edge case: Active but no pumping/monitoring data
        // Treat as "not assigned" (shouldn't happen in normal usage)
        notAssigned++;
      }
    }
  }

  if (legendPanel_) {
    legendPanel_->updateWellCounts(notAssigned, pumpingOnly, monitoringOnly, both);
  }
}

void MainWindow::updateMaterialComboBox() const {
  if (!materialCombo_)
    return;

  // Save current selection
  int currentId = materialCombo_->currentData().toInt();

  // Clear and repopulate
  materialCombo_->clear();

  auto& materialData = Module::ProjectManager::instance().materialData();
  const auto& materials = materialData.getAllMaterials();

  // Add all materials including "Not_Used" (ID 0)
  for (const auto& mat : materials) {
    // Create colored icon for the combo box
    QPixmap pixmap(16, 16);
    pixmap.fill(mat.color());
    QIcon icon(pixmap);

    // Add material to combo box
    materialCombo_->addItem(icon, QString::fromStdString(mat.name()), mat.id());
  }

  // FIXED: Set default to Material1 (ID=1) instead of Not_Used
  if (currentId == -1 || materialCombo_->findData(currentId) < 1) {
    // No valid previous selection - default to Material1 (ID=1)
    int material1Index = materialCombo_->findData(1);
    if (material1Index >= 0) {
      materialCombo_->setCurrentIndex(material1Index);
    } else if (materialCombo_->count() > 1) {
      materialCombo_->setCurrentIndex(1); // Second item (skip Not_Used)
    }
  } else {
    // Restore previous selection
    int index = materialCombo_->findData(currentId);
    materialCombo_->setCurrentIndex(index);
  }
}

void MainWindow::updateMaterialLegend() const {
  if (!legendPanel_)
    return;

  auto& materialData = Module::ProjectManager::instance().materialData();
  legendPanel_->setMaterials(materialData.getAllMaterials());
}

//Helper method to update BC legend
void MainWindow::updateBCLegend() const {
  if (!legendPanel_)
    return;

  auto& bcData = Module::ProjectManager::instance().bcData();
  legendPanel_->setBoundaryConditions(bcData.getAllBCs());
}

void MainWindow::updateBCComboBox() const {
  if (!bcCombo_)
    return;

  // Save current selection
  int currentBCId = bcCombo_->currentData().toInt();

  // Block signals during update
  bcCombo_->blockSignals(true);

  // Clear and repopulate
  bcCombo_->clear();

  // Always add "(Remove BC)" option first
  bcCombo_->addItem("(Remove BC)", -1);
  bcCombo_->insertSeparator(1);

  // Add all BCs from ProjectManager
  auto& bcData = Module::ProjectManager::instance().bcData();
  const auto& allBCs = bcData.getAllBCs();

  for (const auto& bc : allBCs) {
    QString displayName = QString::fromStdString(bc.getName());

    // Get BC type for display
    QString typeStr = QString::fromStdString(Model::bcTypeToString(bc.getType()));
    QString fullName = QString("%1 (%2)").arg(displayName).arg(typeStr);

    bcCombo_->addItem(fullName, bc.getId());
  }

  // Restore selection if still valid
  int index = bcCombo_->findData(currentBCId);
  if (index >= 0) {
    bcCombo_->setCurrentIndex(index);
  } else {
    bcCombo_->setCurrentIndex(0); // Default to "(Remove BC)"
  }

  bcCombo_->blockSignals(false);
}
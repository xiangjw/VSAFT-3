#include "MainWindow.h"
#include "WorkflowGuide.h"
#include "ProjectViewState.h"
#include "ViewStateIO.h"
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
#include "InitialConditionPanel.h"
#include "ControlPanel.h"
#include <QSettings>
#include <QCloseEvent>
#include <QMessageBox>
#include <QCoreApplication>
#include <QApplication>
#include <QStatusBar>
#include <QDataStream>
#include <QDir>
#include <QComboBox>
#include <QTimer>

namespace {
constexpr quint32 kProjectMagic = 0x56534654; // "VSFT"
constexpr quint16 kProjectVersion = 2;       // oldest version loadFile accepts; saveFile writes it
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
    if (magic != kProjectMagic) {
      QApplication::restoreOverrideCursor();
      QMessageBox::warning(this, "VSAFT3",
                           "Invalid file format. This is not a valid VSAFT3 project file.");
      file.close();
      return false;
    }

    quint16 version;
    ds >> version;
    if (version < kProjectVersion) {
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

    const ProjectViewState view = ProjectViewState::readFrom(ds, file, viewStateOffset);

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
      viewPanel_->setViewDirection(static_cast<ViewDirection>(view.viewDirection));
      viewPanel_->setLayerRange(view.minLayer, view.maxLayer);
      viewPanel_->setShowCellBoundaries(view.showEdges != 0);
      viewPanel_->updateLayerRange(view.maxLayer);
    }
    if (vtkView_) {
      vtkView_->setView(static_cast<ViewDirection>(view.viewDirection));
      vtkView_->setVisibleLayerRange(view.minLayer, view.maxLayer);
      vtkView_->onToggleCellBoundaries(view.showEdges != 0);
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
      if (!view.materialVisibility.isEmpty())
        legendPanel_->setMaterialVisibilityStates(view.materialVisibility);
      if (!view.bcVisibility.isEmpty())
        legendPanel_->setBCVisibilityStates(view.bcVisibility);
      if (!view.wellTypeVisibility.isEmpty())
        legendPanel_->setWellTypeVisibilityStates(view.wellTypeVisibility);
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
      if (view.camDistance > 0.0 && view.camPos != view.focalPt) {
        vtkView_->setCameraProperties(view.camPos, view.focalPt, view.viewUp, view.camDistance);
        if (viewPanel_ && !vtkView_->cameraMatchesNamedView()) viewPanel_->showCustomView();
      }
    }
    if (initialConditionPanel_) initialConditionPanel_->onGridChanged();

    QApplication::restoreOverrideCursor();
    updateSaveState(); // enable actRun_ / actSaveAs_ if grid was loaded
    workflowGuide_->setRunSucceeded(false);  // a loaded project has not been run
    setDirty(false);
    // The legend rows change the sidebar's height after Qt relays its layout requests.
    QTimer::singleShot(0, this, &MainWindow::updateSidebarMinimumSize);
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
    quint32 magic = kProjectMagic;
    quint16 version = kProjectVersion;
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

    // View state block, read back by loadFile
    ViewStateIO::capture(vtkView_, viewPanel_, legendPanel_).writeTo(ds);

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

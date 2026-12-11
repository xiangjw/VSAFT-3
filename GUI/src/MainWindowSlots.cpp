#include "MainWindow.h"
#include "ProjectManager.h"
#include "VTKView.h"
#include "LegendPanel.h"
#include "ControlPanel.h"
#include "ViewPanel.h"
#include "MaterialsPanel.h"
#include "BCManagerPanel.h"
#include "ProjectViewState.h"
#include "ViewSettingsFile.h"
#include "ViewStateIO.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QStatusBar>
#include <QComboBox>
#include <QApplication>
#include <QSettings>
#include <QVector3D>
#include "InitialConditionPanel.h"
#include "GridPanel.h"
#include "HardDataPanel.h"
#include "SettingsPanel.h"
// ============ File Menu Slots ============

void MainWindow::onNewProject() {
  if (!checkDirty()) {
    return;
  }

  // Reset project state; projectReplaced refreshes the panels and clears the old mesh even if the grid dialog is cancelled
  if (vtkView_) {
    vtkView_->disablePickingMode();
  }
  Module::ProjectManager::instance().newProject();
  setCurrentFile(QString());

  updateMenuState();
  updateSaveState();

  // Show new grid dialog
  if (gridPanel_) {
    gridPanel_->promptNewGrid();
  }
}

void MainWindow::onProjectReplaced() {
  auto& pm = Module::ProjectManager::instance();
  if (vtkView_) {
    vtkView_->updateGrid(); // the mesh first, including when the project has no grid; it also draws BC nodes and wells
  }
  auto& stressData = pm.stressData();
  const int currentStressId = stressData.getCurrentStressId();
  if (currentStressId >= 0) {
    showCurrentStress(); // updateGrid drew the viewport for this stress
  } else if (stressData.getStressCount() > 0) {
    {
      const QSignalBlocker quiet(&stressData); // the viewport redraw would repeat updateGrid's
      stressData.setCurrentStress(stressData.getAllStresses()[0].id);
    }
    showCurrentStress();
  } else if (legendPanel_) {
    legendPanel_->refreshWellCounts(); // no stress to show; updateGrid drew the wells, the legend counts remain
  }
  refreshProjectPanels();
  if (bcPanel_) {
    if (const Model::Stress* currentStress = stressData.getCurrentStress()) {
      bcPanel_->updateBCUsage(currentStress->nodeBCAssignments);
    }
  }
  if (settingsPanel_) {
    settingsPanel_->loadSettings();
  }
  refreshSettingsConsumers();
  if (initialConditionPanel_) {
    initialConditionPanel_->onGridChanged(); // node count and uniform values of the replaced project
  }
}

void MainWindow::refreshProjectPanels() {
  auto& pm = Module::ProjectManager::instance();
  if (gridPanel_) {
    gridPanel_->updateGridInfo();
  }
  updateMaterialComboBox();
  updateMaterialLegend();
  updateBCLegend();
  updateBCComboBox();
  if (materialsPanel_) {
    materialsPanel_->updateMaterialsList();
    materialsPanel_->updateMaterialUsage(pm.materialData().getAllCellAssignments());
  }
  if (bcPanel_) {
    bcPanel_->refreshBCList();
  }
  if (controlPanel_) {
    controlPanel_->refreshWells(); // wells and stresses
  }
  if (hardDataPanel_) {
    hardDataPanel_->refreshTable();
  }
}

void MainWindow::onOpenProject() {
  if (!checkDirty()) {
    return;
  }

  QString fileName = QFileDialog::getOpenFileName(
      this,
      "Open Project",
      currentFile_.isEmpty() ? QDir::currentPath() : QFileInfo(currentFile_).absolutePath(),
      "VSAFT Project (*.vsp);;VSAFT3 File (*.VS3);;All Files (*.*)"
      );

  if (!fileName.isEmpty()) {
    openProjectFile(fileName);
  }
}

void MainWindow::openProjectFile(const QString& fileName) {
  // loadFile() ends with updateSaveState(), which enables Run and Save As only when the project has a grid.
  if (loadFile(fileName)) {
    setCurrentFile(fileName);
  }
}

void MainWindow::onSaveProject() {
  if (currentFile_.isEmpty()) {
    onSaveAsProject();
    return;
  }

  if (saveFile(currentFile_)) {
    statusBar()->showMessage("Project saved", 2000);
  }
}

void MainWindow::onSaveAsProject() {
  QString selectedFilter;
  QString fileName = QFileDialog::getSaveFileName(
      this,
      "Save Project As",
      currentFile_.isEmpty() ? QDir::currentPath() : currentFile_,
      "VSAFT Project (*.vsp);;VSAFT3 File (*.VS3);;All Files (*.*)",
      &selectedFilter
      );

  if (!fileName.isEmpty()) {
    fileName = addExtension(fileName, selectedFilter);
    if (saveFile(fileName)) {
      setCurrentFile(fileName);
      statusBar()->showMessage("Project saved as: " + fileName, 2000);
    }
  }
}

void MainWindow::onOpenRecentFile() {
  auto action = qobject_cast<QAction*>(sender());
  if (action) {
    if (!checkDirty()) {
      return;
    }

    openProjectFile(action->data().toString());
  }
}

void MainWindow::createUniformGrid(const int nx, const int ny, const int nz, const double dx, const double dy,
                                   const double dz) {
  // 1. Create grid in ProjectManager

  std::string reason;
  if (Module::ProjectManager::instance().createNewGrid(nx, ny, nz, dx, dy, dz, &reason)) {
    // 2. Build grid in VTKView
    if (vtkView_) {
      vtkView_->buildGrid();
    }

    // Panels refreshed from projectReplaced; the layer range is view state, reset here.
    if (viewPanel_ && vtkView_) {
      viewPanel_->updateLayerRange(vtkView_->maxLayerCount()); // the current view's axis, not always Z
    }
    // 6. Update menu state, save state, status bar (createNewGrid marked the project dirty)
    updateMenuState();
    updateSaveState();
    statusBar()->showMessage("Grid created");
  } else {
    QMessageBox::warning(this, "Error",
                         reason.empty() ? QStringLiteral("Failed to create grid") : QString::fromStdString(reason));
  }
}


// ============ Theme Menu Slots ============

void MainWindow::onThemeDefault() {
  applyTheme("default");
  actThemeDefault_->setChecked(true);
  actThemeDark_->setChecked(false);
  actThemeBlue_->setChecked(false);
  writeSettings();
  statusBar()->showMessage("Default theme applied", 2000);
}

void MainWindow::onThemeDark() {
  applyTheme("dark");
  writeSettings();
  statusBar()->showMessage("Dark theme applied", 2000);
}

void MainWindow::onThemeBlue() {
  applyTheme("blue");
  writeSettings();
  statusBar()->showMessage("Blue theme applied", 2000);
}

// ============ Analysis Menu Slots ============

void MainWindow::onRunSimulation() {
  if (controlPanel_) {
    controlPanel_->runSimulation();
  }
}

// ============ Help Menu Slots ============

void MainWindow::onTecplotDirectory() {
  QString dir = QFileInfo(tecplot_.path()).absolutePath();

  QString fileName = QFileDialog::getOpenFileName(
      this,
      "Tecplot Executable File Location",
      dir,
      "Executable Files (*.exe);;All Files (*.*)"
      );

  if (!fileName.isEmpty()) {
    tecplot_.setPath(fileName);
    statusBar()->showMessage("Tecplot directory updated", 2000);
  }
}

// ============ View Menu Slots - Save/Load ============

void MainWindow::onSaveView() {
  QString fileName = QFileDialog::getSaveFileName(
      this,
      "Save View Settings",
      QDir::currentPath(),
      "View Files (*.vvw);;All Files (*.*)"
      );

  if (fileName.isEmpty()) {
    return;
  }

  // Add extension if not present
  fileName = addExtension(fileName, "View Files (*.vvw)");

  QFile file(fileName);
  if (!file.open(QFile::WriteOnly)) {
    QMessageBox::warning(this, "VSAFT3",
                         tr("Cannot save view file %1:\n%2.")
                         .arg(QDir::toNativeSeparators(fileName), file.errorString()));
    return;
  }

  QApplication::setOverrideCursor(Qt::WaitCursor);
  statusBar()->showMessage("Saving view...");

  QDataStream out(&file);
  out.setVersion(QDataStream::Qt_6_0);
  ViewSettingsFile::write(out, ViewStateIO::capture(vtkView_, viewPanel_, legendPanel_));
  file.close();

  QApplication::restoreOverrideCursor();
  statusBar()->showMessage(QString("View saved to %1").arg(fileName), 3000);
}

void MainWindow::onLoadView() {
  QString fileName = QFileDialog::getOpenFileName(
      this,
      "Load View Settings",
      QDir::currentPath(),
      "View Files (*.vvw);;All Files (*.*)"
      );

  if (fileName.isEmpty()) {
    return;
  }

  QFile file(fileName);
  if (!file.open(QFile::ReadOnly)) {
    QMessageBox::warning(this, "VSAFT3",
                         QString("Cannot open view file %1:\n%2")
                         .arg(QDir::toNativeSeparators(fileName), file.errorString()));
    return;
  }

  QApplication::setOverrideCursor(Qt::WaitCursor);
  statusBar()->showMessage("Loading view...");

  QDataStream in(&file);
  in.setVersion(QDataStream::Qt_6_0);

  ProjectViewState view;
  if (!ViewSettingsFile::read(in, view)) {
    QApplication::restoreOverrideCursor();
    QMessageBox::warning(this, "VSAFT3",
                         "Invalid view file format.");
    file.close();
    return;
  }
  file.close();

  try {
    ViewStateIO::apply(vtkView_, viewPanel_, legendPanel_, view);

    QApplication::restoreOverrideCursor();
    statusBar()->showMessage(QString("View loaded from %1").arg(fileName), 3000);

  } catch (const std::exception& e) {
    QApplication::restoreOverrideCursor();
    QMessageBox::critical(this, "Error Loading View",
                          QString("Failed to load view settings:\n%1").arg(e.what()));
  }
}

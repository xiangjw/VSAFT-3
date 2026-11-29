#include "MainWindow.h"
#include "WorkflowGuide.h"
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
// ============ File Menu Slots ============

void MainWindow::onNewProject() {
  if (!checkDirty()) {
    return;
  }

  // Reset project state
  Module::ProjectManager::instance().newProject();
  if (vtkView_) {
    vtkView_->disablePickingMode();
    vtkView_->updateGrid(); // the empty project clears the old mesh even if the grid dialog is cancelled
  }
  setCurrentFile(QString());
  workflowGuide_->setRunSucceeded(false);

  if (actRun_) {
    actRun_->setEnabled(false);
  }

  // The panels follow the empty project now, not only after a grid is created: the grid dialog can be cancelled.
  // Same refresh as loadFile for the panels that read the reset model data.
  auto& pm = Module::ProjectManager::instance();
  if (initialConditionPanel_) {
    initialConditionPanel_->loadInitialConditions(); // uniform values and enabled controls of the reset project
  }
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
  // newProject() cleared hard data and wells with their signals blocked: their views are not told otherwise.
  if (hardDataPanel_) {
    hardDataPanel_->refreshTable();
  }
  if (legendPanel_) {
    legendPanel_->refreshWellCounts();
  }
  updateMenuState();
  updateSaveState();

  // Show new grid dialog
  if (gridPanel_) {
    gridPanel_->promptNewGrid();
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
    if (loadFile(fileName)) {
      setCurrentFile(fileName);
      if (actRun_) {
        actRun_->setEnabled(true);
      }
    }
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

    QString fileName = action->data().toString();
    if (loadFile(fileName)) {
      setCurrentFile(fileName);
    }
  }
}

void MainWindow::createUniformGrid(const int nx, const int ny, const int nz, const double dx, const double dy,
                                   const double dz) {
  // 1. Create grid in ProjectManager

  if (Module::ProjectManager::instance().createNewGrid(nx, ny, nz, dx, dy, dz)) {
    // 2. Build grid in VTKView
    if (vtkView_) {
      vtkView_->buildGrid(nx, ny, nz, dx, dy, dz);
    }

    // 3. Update materials panel
    if (materialsPanel_) {
      materialsPanel_->updateMaterialsList();
      auto& materialData = Module::ProjectManager::instance().materialData();
      materialsPanel_->updateMaterialUsage(materialData.getAllCellAssignments());
    }

    // 4. Update material combo box
    updateMaterialComboBox();

    // 5. Update legend panel
    updateMaterialLegend();
    if (viewPanel_) {
      viewPanel_->updateLayerRange(nz); // Top view shows Z-layers
    }
    if (initialConditionPanel_) {
      initialConditionPanel_->onGridChanged();
    }
    if (gridPanel_) {
      gridPanel_->updateGridInfo();
    }
    // 6. Update menu state, save state, status bar (createNewGrid marked the project dirty)
    updateMenuState();
    updateSaveState();
    statusBar()->showMessage("Grid created");
  } else {
    QMessageBox::warning(this, "Error", "Failed to create grid");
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
  QFileInfo checkFile(tecplotExe_);
  QString dir = checkFile.absolutePath();

  QString fileName = QFileDialog::getOpenFileName(
      this,
      "Tecplot Executable File Location",
      dir,
      "Executable Files (*.exe);;All Files (*.*)"
      );

  if (!fileName.isEmpty()) {
    tecplotExe_ = fileName.trimmed();
    writeSettings();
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

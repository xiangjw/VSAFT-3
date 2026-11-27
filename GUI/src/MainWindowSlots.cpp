#include "MainWindow.h"
#include "ProjectManager.h"
#include "VTKView.h"
#include "LegendPanel.h"
#include "ControlPanel.h"
#include "ViewPanel.h"
#include "MaterialsPanel.h"
#include "ProjectViewState.h"
#include "ViewSettingsFile.h"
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
// ============ File Menu Slots ============

void MainWindow::onNewProject() {
  if (!checkDirty()) {
    return;
  }

  // Reset project state
  Module::ProjectManager::instance().newProject();
  setCurrentFile(QString());

  if (actRun_) {
    actRun_->setEnabled(false);
  }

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
    setDirty(false);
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
      setDirty(false);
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

  if (bool success = Module::ProjectManager::instance().createNewGrid(nx, ny, nz, dx, dy, dz)) {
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
    // 6. Update menu state, save state, dirty flag, status bar
    updateMenuState();
    updateSaveState();
    setDirty(true);
    statusBar()->showMessage("Grid created");
  } else {
    QMessageBox::warning(this, "Error", "Failed to create grid");
  }
}


// ============ Edit Menu Slots ============

void MainWindow::onEditBoundary() const {
  statusBar()->showMessage("Edit boundary conditions", 2000);
}

void MainWindow::onEditMaterials() const {
  statusBar()->showMessage("Edit materials", 2000);
}

void MainWindow::onEditWell() const {
  statusBar()->showMessage("Edit wells", 2000);
}

void MainWindow::onEditPump() const {
  statusBar()->showMessage("Edit pumping/injection", 2000);
}

void MainWindow::onEditMonitoring() const {
  statusBar()->showMessage("Edit monitoring points", 2000);
}

void MainWindow::onEditObservation() const {
  statusBar()->showMessage("Edit observation points", 2000);
}

void MainWindow::onEditHardData() const {
  statusBar()->showMessage("Edit hard data", 2000);
}

void MainWindow::onEditGroup() const {
  statusBar()->showMessage("Edit group definition", 2000);
}

// ============ View Menu Slots ============

void MainWindow::onResetView() const {
  vtkView_->resetCamera();
  statusBar()->showMessage("Camera reset");
}

void MainWindow::onToggleWireframe(const bool enabled) const {
  statusBar()->showMessage(enabled ? "Wireframe enabled" : "Wireframe disabled", 2000);
}

void MainWindow::onToggleEdges(const bool enabled) const {
  if (vtkView_) {
    vtkView_->onToggleCellBoundaries(enabled);
    statusBar()->showMessage(enabled ? "Edges shown" : "Edges hidden", 2000);
  }
}

void MainWindow::onSetView(ViewDirection direction) const {
  const char* viewNames[] = {"Top", "Bottom", "Front", "Back", "Left", "Right"};
  statusBar()->showMessage(QString("View set to: %1").arg(viewNames[static_cast<int>(direction)]), 2000);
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
  QFileInfo checkFile(tecPlotDir_);
  QString dir = checkFile.absolutePath();

  QString fileName = QFileDialog::getOpenFileName(
      this,
      "Tecplot Executable File Location",
      dir,
      "Executable Files (*.exe);;All Files (*.*)"
      );

  if (!fileName.isEmpty()) {
    tecPlotDir_ = fileName.trimmed();
    writeSettings();
    statusBar()->showMessage("Tecplot directory updated", 2000);
  }
}

void MainWindow::onUserGuide() const {
  statusBar()->showMessage("Opening user guide...", 2000);
}

// ============ View Menu Slots - Save/Load ============

ProjectViewState MainWindow::captureViewState() const {
  ProjectViewState state;
  state.viewDirection = static_cast<qint32>(vtkView_ ? vtkView_->getCurrentViewDirection() : ViewDirection::Top);
  state.minLayer = viewPanel_ ? viewPanel_->getMinLayer() : 1;
  state.maxLayer = viewPanel_ ? viewPanel_->getMaxLayer() : 1;
  state.showEdges = viewPanel_ ? (viewPanel_->getShowCellBoundaries() ? 1 : 0) : 0;
  if (vtkView_) {
    vtkView_->getCameraProperties(state.camPos, state.focalPt, state.viewUp, state.camDistance);
  }
  if (legendPanel_) {
    state.materialVisibility = legendPanel_->getMaterialVisibilityStates();
    state.bcVisibility = legendPanel_->getBCVisibilityStates();
    state.wellTypeVisibility = legendPanel_->getWellTypeVisibilityStates();
  }
  return state;
}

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
  ViewSettingsFile::write(out, captureViewState());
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
    // Apply the loaded settings
    if (vtkView_) {
      vtkView_->setView(static_cast<ViewDirection>(view.viewDirection));
      vtkView_->setCameraProperties(view.camPos, view.focalPt, view.viewUp, view.camDistance);
      vtkView_->setVisibleLayerRange(view.minLayer, view.maxLayer);
      vtkView_->onToggleCellBoundaries(view.showEdges != 0);
    }
    if (legendPanel_ && !view.materialVisibility.isEmpty()) {
      legendPanel_->setMaterialVisibilityStates(view.materialVisibility);
      legendPanel_->setBCVisibilityStates(view.bcVisibility);
      legendPanel_->setWellTypeVisibilityStates(view.wellTypeVisibility);
    }
    if (viewPanel_) {
      viewPanel_->setViewDirection(static_cast<ViewDirection>(view.viewDirection));
      viewPanel_->setLayerRange(view.minLayer, view.maxLayer);
      viewPanel_->setShowCellBoundaries(view.showEdges != 0);
    }

    QApplication::restoreOverrideCursor();
    statusBar()->showMessage(QString("View loaded from %1").arg(fileName), 3000);

  } catch (const std::exception& e) {
    QApplication::restoreOverrideCursor();
    QMessageBox::critical(this, "Error Loading View",
                          QString("Failed to load view settings:\n%1").arg(e.what()));
  }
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

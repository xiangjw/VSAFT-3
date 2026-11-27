#include "MainWindow.h"
#include "ThemeLoader.h"
#include "WorkflowGuide.h"
#include "ProjectViewState.h"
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
  tecplotExe_ = settings.value("TecPlot Directory", QString()).toString();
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
  settings.setValue("TecPlot Directory", tecplotExe_);
  settings.endGroup();

  // Save current theme
  settings.beginGroup("Theme");
  settings.setValue("current theme", currentTheme_);
  settings.endGroup();

  settings.sync();
}


void MainWindow::setDirty(const bool dirty) {
  if (workflowGuide_) {
    if (dirty) {
      workflowGuide_->setRunSucceeded(false);  // an edit makes the last run stale
    }
    workflowGuide_->refresh();  // every project edit, load and new goes through here
  }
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


void MainWindow::applyTheme(const QString& themeName) {
  currentTheme_ = themeName;
  const QString message = Theme::apply(themeName, this);
  if (!message.isEmpty()) {
    statusBar()->showMessage(message, 3000);
  }
}


void MainWindow::onCurrentStressChanged(const int stressId) const {
  Q_UNUSED(stressId);

  // ✅ ADD THIS: Update BC node visualization when stress changes
  if (vtkView_) {
    vtkView_->onCurrentStressChanged();
  }

  // Update well counts in legend
  if (legendPanel_) {
    legendPanel_->refreshWellCounts();
  }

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

void MainWindow::updateMaterialComboBox() const {
  MaterialsPanel::populateAssignCombo(materialCombo_);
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
  BCManagerPanel::populateAssignCombo(bcCombo_);
}
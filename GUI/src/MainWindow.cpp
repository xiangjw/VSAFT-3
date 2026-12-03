#include "MainWindow.h"
#include "ThemeLoader.h"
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
#include "TecplotLauncher.h"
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
#include <QLayout>
#include <QAction>
#include <QToolBar>
#include <QPainter>
#include <QPixmap>
#include <QImage>
#include <QScrollArea>
#include <QTabWidget>
#include <algorithm>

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
  const auto windowSize = settings.value("Window Size", QSize(1400, 900)).toSize();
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
  settings.beginGroup(TecplotLauncher::kTecplotGroup);
  tecplotExe_ = settings.value(TecplotLauncher::kTecplotExeKey, QString()).toString();
  settings.endGroup();

  // Restore and apply theme
  settings.beginGroup("Theme");
  QString savedTheme = settings.value("current theme", "default").toString();
  settings.endGroup();

  // Apply the saved theme
  applyTheme(savedTheme);
  setMinimumWidth(1100);
  updateSidebarMinimumSize();
  resize(windowSize);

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

void MainWindow::updateSidebarMinimumSize() {
  // Include the content hidden in the right scroll area in the window minimum.
  // The left tabs scroll vertically instead, so Inspect stays visible below them.
  ensurePolished();
  auto* content = rightScrollArea_->widget();
  legendPanel_->updateGeometry();
  content->layout()->invalidate();
  const int frame = 2 * rightScrollArea_->frameWidth();
  const int width = rightScrollArea_->minimumWidth() - frame;
  const int height = std::max(content->minimumSizeHint().height(), content->heightForWidth(width));
  rightScrollArea_->setMinimumHeight(height + frame);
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
  settings.beginGroup(TecplotLauncher::kTecplotGroup);
  settings.setValue(TecplotLauncher::kTecplotExeKey, tecplotExe_);
  settings.endGroup();

  // Save current theme
  settings.beginGroup("Theme");
  settings.setValue("current theme", currentTheme_);
  settings.endGroup();

  settings.sync();
}


void MainWindow::updateMenuState() const {
  if (actSave_) {
    actSave_->setEnabled(Module::ProjectManager::instance().isDirty() && !currentFile_.isEmpty());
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
  if (actPropertyView_) {
    actPropertyView_->setEnabled(hasGrid);
    propertyCombo_->setEnabled(hasGrid);
  }
}


void MainWindow::applyTheme(const QString& themeName) {
  currentTheme_ = themeName;
  const QString message = Theme::apply(themeName, this);
  if (!message.isEmpty()) {
    statusBar()->showMessage(message, 3000);
  }
  tintToolbarIcons(themeName != "default");
}

// The toolbar PNGs are dark line art: on a dark toolbar they read as disabled, so recolour them there
void MainWindow::tintToolbarIcons(const bool light) {
  // Recolour only the dark, grey line-art pixels; coloured parts (Run, About, the blue plus on New) are kept
  const auto tinted = [](const QPixmap& source, const QColor& color, const bool keepColour) {
    QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
      for (int x = 0; x < image.width(); ++x) {
        const QColor c = image.pixelColor(x, y);
        if (c.alpha() == 0 || (keepColour && c.saturation() > 90) || c.lightness() > 110) continue;
        QColor out = color;
        out.setAlpha(c.alpha());
        image.setPixelColor(x, y, out);
      }
    }
    return QPixmap::fromImage(image);
  };
  for (auto* toolbar : findChildren<QToolBar*>()) {
    for (auto* action : toolbar->actions()) {
      if (action->icon().isNull()) continue;
      if (!action->property("baseIcon").isValid()) action->setProperty("baseIcon", action->icon());
      const QIcon base = action->property("baseIcon").value<QIcon>();
      if (!light) {
        action->setIcon(base);
        continue;
      }
      const QSize size(48, 48);
      QIcon icon;
      icon.addPixmap(tinted(base.pixmap(size), QColor("#e6e6e6"), true), QIcon::Normal, QIcon::Off);
      icon.addPixmap(tinted(base.pixmap(size), QColor("#6a6a6a"), false), QIcon::Disabled, QIcon::Off);
      icon.addPixmap(base.pixmap(size, QIcon::Normal, QIcon::On), QIcon::Normal, QIcon::On);  // checked tile is tinted: keep the dark glyph
      action->setIcon(icon);
    }
  }
}


void MainWindow::onCurrentStressChanged(const int stressId) const {
  Q_UNUSED(stressId);

  // ✅ ADD THIS: Update BC node visualization when stress changes
  if (vtkView_) {
    vtkView_->onCurrentStressChanged();
  }

  // VTKView::onCurrentStressChanged already redrew the wells; only the legend counts remain
  if (legendPanel_) {
    legendPanel_->refreshWellCounts();
  }

  // ✅ ADD THIS: Show current stress name in status bar
  auto& stressData = Module::ProjectManager::instance().stressData();

  if (const Model::Stress* currentStress = stressData.getCurrentStress()) {
    statusBar()->showMessage(QString("Current stress: %1").arg(QString::fromStdString(currentStress->name)), 3000);
  }
}

void MainWindow::refreshWells() const {
  if (legendPanel_) legendPanel_->refreshWellCounts();
  if (vtkView_) vtkView_->updateWellsVisualization();
}

void MainWindow::updateMaterialComboBox() const {
  MaterialsPanel::populateAssignCombo(materialCombo_);
}

void MainWindow::updateMaterialLegend() const {
  if (!legendPanel_)
    return;

  auto& materialData = Module::ProjectManager::instance().materialData();
  legendPanel_->setMaterials(materialData.getAllMaterials(), false); // new/loaded project: start all visible
}

//Helper method to update BC legend
void MainWindow::updateBCLegend() const {
  if (!legendPanel_)
    return;

  auto& bcData = Module::ProjectManager::instance().bcData();
  legendPanel_->setBoundaryConditions(bcData.getAllBCs(), false); // new/loaded project: start all visible
}

void MainWindow::updateBCComboBox() const {
  BCManagerPanel::populateAssignCombo(bcCombo_);
}

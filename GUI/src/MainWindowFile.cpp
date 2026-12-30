#include "MainWindow.h"
#include "ProjectViewState.h"
#include "ViewStateIO.h"
#include "ProjectManager.h"
#include "EligibilityPrompt.h"
#include "SimulationEligibility.h"
#include "ProjectFile.h"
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
#include <QDir>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>

namespace {
void showProjectRepairs(QWidget* parent, const std::vector<Module::WellSeriesRepair>& repairs) {
  QDialog dialog(parent);
  dialog.setWindowTitle(QObject::tr("Project Loaded With Changes"));
  auto* layout = new QVBoxLayout(&dialog);
  auto* summary = new QLabel(QObject::tr("Well series repairs: %1. Save the project to keep the changes.")
                                 .arg(repairs.size()), &dialog);
  summary->setWordWrap(true);
  layout->addWidget(summary);

  auto* details = new QPlainTextEdit(&dialog);
  details->setReadOnly(true);
  details->setAccessibleName(QObject::tr("Well series repair details"));
  layout->addWidget(details);

  constexpr size_t repairsPerPage = 10;
  const auto pageCount = 1 + (repairs.size() - 1) / repairsPerPage;
  auto* page = new QSpinBox(&dialog);
  page->setRange(1, static_cast<int>(pageCount));
  page->setPrefix(QObject::tr("Page "));
  page->setSuffix(QObject::tr(" of %1").arg(pageCount));
  page->setAccessibleName(QObject::tr("Repair details page"));
  layout->addWidget(page, 0, Qt::AlignLeft);
  page->setVisible(pageCount > 1);
  const auto showPage = [details, &repairs](int number) {
    const size_t begin = (number - 1) * repairsPerPage;
    const size_t end = std::min(begin + repairsPerPage, repairs.size());
    QStringList lines;
    for (size_t i = begin; i < end; ++i) lines.append(repairs[i].text());
    details->setPlainText(lines.join(QStringLiteral("\n")));
  };
  QObject::connect(page, &QSpinBox::valueChanged, &dialog, showPage);
  showPage(1);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dialog);
  layout->addWidget(buttons);
  QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  dialog.adjustSize();
  dialog.exec();
}
} // namespace

bool MainWindow::checkDirty() {
  if (!Module::ProjectManager::instance().isDirty()) {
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
      return !Module::ProjectManager::instance().isDirty(); // Return true if save succeeded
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

  // Update window title
  QString title = "VSAFT3";
  if (!currentFile_.isEmpty()) {
    title += " - " + strippedName(currentFile_);
  } else {
    title += " - untitled";
  }
  setWindowTitle(title);
  if (controlPanel_)
    controlPanel_->setProjectFile(currentFile_);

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

  updateMenuState();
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

namespace {
void showLoadError(QWidget* parent, const Module::ProjectLoadResult& r, const QString& fileName) {
  using E = Module::ProjectLoadError;
  switch (r.error) {
  case E::CannotOpen:
    QMessageBox::warning(parent, "VSAFT3",
                         QString("Failed to open file %1.\n%2")
                         .arg(QDir::toNativeSeparators(fileName), r.detail));
    break;
  case E::BadMagic:
    QMessageBox::warning(parent, "VSAFT3",
                         "Invalid file format. This is not a valid VSAFT3 project file.");
    break;
  case E::OldVersion:
    QMessageBox::warning(parent, "VSAFT3", "This file was saved with an older format and cannot be opened.");
    break;
  case E::NoStresses:
    QMessageBox::warning(parent, "VSAFT3", "This project has no stress, so it cannot be opened.");
    break;
  default: // BadOffset, Truncated, BadBody
    QMessageBox::critical(parent, "VSAFT3",
                          r.detail.isEmpty() ? QString("Failed to load project data.")
                                             : QString("Failed to load project data.\n%1").arg(r.detail));
    break;
  }
}
}

bool MainWindow::loadFile(const QString& fileName) {
  try {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    statusBar()->showMessage("Loading project...");

    const Module::ProjectLoadResult loaded = Module::loadProjectFile(fileName);
    if (!loaded.ok()) {
      QApplication::restoreOverrideCursor();
      showLoadError(this, loaded, fileName);
      return false;
    }
    const ProjectViewState view = ProjectViewState::fromBytes(loaded.viewBlock);

    // projectReplaced (emitted by the load) already refreshed the mesh and every panel.
    ViewStateIO::apply(vtkView_, viewPanel_, legendPanel_, view);

    QApplication::restoreOverrideCursor();
    updateSaveState(); // enable actRun_ / actSaveAs_ if grid was loaded
    // The legend rows change the sidebar's height after Qt relays its layout requests.
    QTimer::singleShot(0, this, &MainWindow::updateSidebarMinimumSize);
    statusBar()->showMessage("Project loaded", 2000);
    if (!loaded.repairs.empty()) showProjectRepairs(this, loaded.repairs);
    return true;
  } catch (const std::exception& e) {
    QApplication::restoreOverrideCursor();
    QMessageBox::critical(this, "Error Loading Project",
                          QString("Failed to load project:\n%1").arg(e.what()));
    return false;
  }
}

bool MainWindow::saveFile(const QString& fileName) {
  auto& project = Module::ProjectManager::instance();
  if (!EligibilityPrompt::confirmSave(this, Module::assessSimulationInput(project))) return false;
  try {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    statusBar()->showMessage("Saving project...");

    const Module::ProjectSaveResult saved = Module::saveProjectFile(
        fileName, ViewStateIO::capture(vtkView_, viewPanel_, legendPanel_).toBytes());
    QApplication::restoreOverrideCursor();
    if (!saved.ok()) {
      statusBar()->clearMessage();
      QMessageBox::warning(this, "VSAFT3",
                           tr("Cannot write file %1:\n%2")
                           .arg(QDir::toNativeSeparators(fileName), saved.detail));
      return false;
    }

    statusBar()->showMessage("Project saved", 2000);
    return true;
  } catch (const std::exception& e) {
    QApplication::restoreOverrideCursor();
    QMessageBox::critical(this, "Error Saving Project",
                          QString("Failed to save project:\n%1").arg(e.what()));
    return false;
  }
}

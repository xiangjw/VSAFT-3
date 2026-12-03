#include "TecplotLauncher.h"
#include "TecplotResults.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QSettings>
#include <QMessageBox>
#include <QProcess>
#include <QStringList>
#include <QWidget>

namespace {

void launch(QWidget* parent, const QString& tecplotExe, const QStringList& arguments) {
  auto* process = new QProcess(parent);
  process->setWorkingDirectory(QCoreApplication::applicationDirPath());
  process->start(tecplotExe, arguments);
}

// VSAFT2's registry value, then the path Tecplot records for itself (a one-element array, forward slashes)
QString findInRegistry() {
  const QString vsaft2 = QSettings("HKEY_CURRENT_USER\\Software\\MMOC\\TECPLOT", QSettings::NativeFormat)
                             .value("Name").toString();
  if (QFileInfo::exists(vsaft2)) {
    return vsaft2;
  }
  const QString tecplot = QSettings("HKEY_CURRENT_USER\\Software\\Tecplot\\Chorus", QSettings::NativeFormat)
                              .value("Tecplot360ExePath/1/subkey").toString();
  return QFileInfo::exists(tecplot) ? QDir::toNativeSeparators(tecplot) : QString();
}

// Checked on every run: keep the known path, else look in the registry and remember what is found, else warn.
bool ensureTecplot(QWidget* parent, QString& tecplotExe) {
  if (QFileInfo::exists(tecplotExe)) {
    return true;
  }
  tecplotExe = findInRegistry();
  if (tecplotExe.isEmpty()) {
    QMessageBox::warning(parent, "Tecplot Not Found",
                         "Tecplot was not found. Please set it with Help > Tecplot Directory.");
    return false;
  }
  QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
  settings.beginGroup("TecPlot"); // same key MainWindow reads at startup
  settings.setValue("TecPlot Directory", tecplotExe);
  return true;
}

// Empty when Tecplot is missing (after a warning) or the user cancels
QString pickSimulationDir(QWidget* parent, QString& tecplotExe) {
  if (!ensureTecplot(parent, tecplotExe)) {
    return {};
  }
  return QFileDialog::getExistingDirectory(parent, "Select Simulation Directory", QDir::currentPath(),
                                           QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
}

} // namespace

namespace TecplotLauncher {

void plotPickedFile(QWidget* parent, QString& tecplotExe, const QString& title, const QString& macro) {
  if (!ensureTecplot(parent, tecplotExe)) {
    return;
  }
  QString fileName = QFileDialog::getOpenFileName(parent, title, QDir::currentPath(),
                                                  "Data Files (*.dat);;Text Files (*.txt);;All Files (*.*)");
  if (!fileName.isEmpty()) {
    launch(parent, tecplotExe, {fileName, macro});
  }
}

void plotSimulationFile(QWidget* parent, QString& tecplotExe, const TecplotResults::Item& item) {
  QString dir = pickSimulationDir(parent, tecplotExe);
  if (!dir.isEmpty()) {
    launch(parent, tecplotExe, {TecplotResults::dataPath(dir, item.dataFile), item.macro});
  }
}

void plotPropertyField(QWidget* parent, QString& tecplotExe) {
  QString dir = pickSimulationDir(parent, tecplotExe);
  if (!dir.isEmpty()) {
    const auto& item = TecplotResults::kPropertyField;
    launch(parent, tecplotExe, {TecplotResults::dataPath(dir, item.dataFile), item.macro});
  }
}

} // namespace TecplotLauncher

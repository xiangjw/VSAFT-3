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

QString settingsKey() {
  return QString(TecplotLauncher::kTecplotGroup) + '/' + TecplotLauncher::kTecplotExeKey;
}

void launch(QWidget* parent, const QString& tecplotExe, const QStringList& arguments) {
  auto* process = new QProcess(parent);
  process->setWorkingDirectory(QCoreApplication::applicationDirPath());
  process->start(tecplotExe, arguments);
}

} // namespace

TecplotLauncher::TecplotLauncher(RegistryLookup lookup)
    : lookup_(std::move(lookup)),
      exe_(QSettings(QCoreApplication::organizationName(), QCoreApplication::applicationName())
               .value(settingsKey()).toString()) {}

// VSAFT2's registry value, then the path Tecplot records for itself (a one-element array, forward slashes)
QString TecplotLauncher::findInRegistry() {
  const QString vsaft2 = QSettings("HKEY_CURRENT_USER\\Software\\MMOC\\TECPLOT", QSettings::NativeFormat)
                             .value("Name").toString();
  if (QFileInfo::exists(vsaft2)) {
    return vsaft2;
  }
  const QString tecplot = QSettings("HKEY_CURRENT_USER\\Software\\Tecplot\\Chorus", QSettings::NativeFormat)
                              .value("Tecplot360ExePath/1/subkey").toString();
  return QFileInfo::exists(tecplot) ? QDir::toNativeSeparators(tecplot) : QString();
}

void TecplotLauncher::setPath(const QString& path) {
  exe_ = path.trimmed();
  QSettings(QCoreApplication::organizationName(), QCoreApplication::applicationName()).setValue(settingsKey(), exe_);
}

QString TecplotLauncher::resolve() {
  if (QFileInfo::exists(exe_)) {
    return exe_;
  }
  const QString found = lookup_();
  if (!found.isEmpty()) {
    setPath(found);
  }
  return found;
}

bool TecplotLauncher::ensureTecplot(QWidget* parent) {
  if (!resolve().isEmpty()) {
    return true;
  }
  QMessageBox::warning(parent, "Tecplot Not Found", "Tecplot was not found. Please set it with Help > Tecplot Directory.");
  return false;
}

void TecplotLauncher::plotPickedFile(QWidget* parent, const QString& title, const QString& macro) {
  if (!ensureTecplot(parent)) {
    return;
  }
  QString fileName = QFileDialog::getOpenFileName(parent, title, QDir::currentPath(),
                                                  "Data Files (*.dat);;Text Files (*.txt);;All Files (*.*)");
  if (!fileName.isEmpty()) {
    launch(parent, exe_, {fileName, macro});
  }
}

void TecplotLauncher::plotSimulationFile(QWidget* parent, const TecplotResults::Item& item) {
  if (!ensureTecplot(parent)) {
    return;
  }
  QString dir = QFileDialog::getExistingDirectory(parent, "Select Simulation Directory", QDir::currentPath(),
                                                  QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
  if (!dir.isEmpty()) {
    launch(parent, exe_, {TecplotResults::dataPath(dir, item.dataFile), item.macro});
  }
}

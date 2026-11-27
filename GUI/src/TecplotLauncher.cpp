#include "TecplotLauncher.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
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

// Empty when Tecplot is not set (after a warning) or the user cancels
QString pickSimulationDir(QWidget* parent, const QString& tecplotExe) {
  if (tecplotExe.isEmpty()) {
    QMessageBox::warning(parent, "Tecplot Not Configured",
                         "Please set the Tecplot directory first (Help > Tecplot Directory)");
    return {};
  }
  return QFileDialog::getExistingDirectory(parent, "Select Simulation Directory", QDir::currentPath(),
                                           QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
}

} // namespace

namespace TecplotLauncher {

void plotPickedFile(QWidget* parent, const QString& tecplotExe, const QString& title, const QString& macro) {
  QString fileName = QFileDialog::getOpenFileName(parent, title, QDir::currentPath(),
                                                  "Data Files (*.dat);;Text Files (*.txt);;All Files (*.*)");
  if (!fileName.isEmpty() && !tecplotExe.isEmpty()) {
    launch(parent, tecplotExe, {fileName, macro});
  }
}

void plotSimulationFile(QWidget* parent, const QString& tecplotExe, const QString& dataFile, const QString& macro) {
  QString dir = pickSimulationDir(parent, tecplotExe);
  if (!dir.isEmpty()) {
    launch(parent, tecplotExe, {dir + "\\" + dataFile, macro});
  }
}

void plotPropertyField(QWidget* parent, const QString& tecplotExe) {
  QString dir = pickSimulationDir(parent, tecplotExe);
  if (!dir.isEmpty()) {
    // ponytail: one quoted argument kept from the old code (behavior freeze); likely should be two like the rest
    launch(parent, tecplotExe, {"\"" + dir + "\\property.dat\" contour.mcr"});
  }
}

} // namespace TecplotLauncher

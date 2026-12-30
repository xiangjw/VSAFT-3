#include "SimulationInput.h"
#include "SimulationInputFiles.h"
#include "ProjectManager.h"
#include "BoundaryConditionData.h"
#include "GridData.h"
#include "MaterialData.h"
#include "SimulationFileWrite.h"
#include "SimulationMesh.h"
#include "Stress.h"
#include "StressData.h"
#include "TimeStepData.h"
#include "WellData.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QTextStream>

namespace Module {
namespace {

constexpr const char* kGrid = "grid.dat";
constexpr const char* kProblem = "problem.dat";
constexpr const char* kSimulation = "simulation.dat";
constexpr const char* kSources = "sources.dat";
constexpr const char* kTime = "time.dat";
constexpr const char* kMaterial = "material.dat";
constexpr const char* kObwell = "obwell.dat";
constexpr const char* kNode = "node.dat";
constexpr const char* kElement = "element.dat";
constexpr const char* kBoundary = "boundary.dat";
constexpr const char* kBc = "bc.dat";
constexpr const char* kInverseObservations = "InvObs.dat";

constexpr const char* kControl = "vsaft3.con";
constexpr const char* kOutput = "output.dat";
constexpr const char* kPlot = "plot.dat";

// vsaft3.con lists these in the order the solver expects. output.dat and plot.dat are written by the solver.
constexpr const char* kControlList[] = {kGrid, kProblem, kSimulation, kSources, kTime, kMaterial, kObwell,
                                        kNode, kElement, kBoundary, kBc, kOutput, kPlot};

bool writeControlFile(const std::string& path, bool isForward, std::string& errorMessage) {
  QFile file(QString::fromStdString(path));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = std::string("Cannot create ") + kControl;
    return false;
  }
  QTextStream out(&file);
  out << (isForward ? 0 : 1) << "\n";
  for (const char* name : kControlList)
    out << name << "\n";
  return finishSimulationFile(out, file, errorMessage);
}

} // namespace

QStringList filesARunReplaces(const QString& folder) {
  QStringList found;
  for (const char* name : {kControl, kOutput, kPlot}) {
    if (QFileInfo::exists(QDir(folder).filePath(QLatin1String(name))))
      found << QLatin1String(name);
  }
  return found;
}

bool writeSimulationInput(const ProjectManager& pm, const Model::SimulationMesh& mesh,
                          const std::string& directory, std::string& errorMessage) {
  const auto& settings = pm.modelSettings();
  const bool isForward = settings.modelType() == Model::ModelSettings::ModelType::Forward;
  const bool hasTransport = settings.hasTransport();
  const auto path = [&](const char* name) { return directory + "/" + name; };

  if (!writeControlFile(path(kControl), isForward, errorMessage))
    return false;

  const auto& grid = pm.gridData();
  const auto& materials = pm.materialData();
  const auto& stresses = pm.stressData();
  if (!grid.exportGridFile(path(kGrid), errorMessage, mesh))
    return false;
  if (!grid.exportNodeFile(path(kNode), pm.initialConditionData(), errorMessage, mesh))
    return false;
  const auto materialRows = materials.simulationMaterialRows(
      mesh, isForward, [&grid](const vtkIdType cell) { return grid.cellPropertyMask(cell).any(); },
      [&grid](const vtkIdType cell) { return grid.getCellProperties(static_cast<int>(cell)); });
  if (!materials.exportElementFile(path(kElement), grid.grid(), mesh, materialRows, errorMessage))
    return false;
  if (!materials.exportMaterialFile(path(kMaterial), hasTransport, materialRows, errorMessage))
    return false;
  if (!settings.exportProblemFile(path(kProblem), errorMessage))
    return false;
  if (!settings.exportSimulationFile(path(kSimulation), errorMessage))
    return false;
  if (!stresses.exportBoundaryFiles(path(kBoundary), path(kBc), pm.bcData(), errorMessage, mesh))
    return false;
  if (!pm.timeStepData().exportToFile(path(kTime), settings.usesTimeFile(), settings.usesOutputControl(),
                                      errorMessage))
    return false;
  if (!stresses.exportSourcesFile(path(kSources), pm.wellData(), grid, mesh, hasTransport, settings.tracePulse(),
                                  pm.timeStepData().totalSimulationTime(), errorMessage))
    return false;
  // The solver reads obwell.dat for both problem types.
  if (!stresses.exportMonitoringFile(path(kObwell), pm.wellData(), grid, mesh, errorMessage))
    return false;

  if (!isForward) {
    if (!settings.exportInverseFiles(directory, errorMessage))
      return false;
    if (!stresses.exportObservationFile(path(kInverseObservations), pm.wellData(), grid, mesh, hasTransport,
                                        errorMessage))
      return false;
  }
  return true;
}

namespace {

bool commitFileAtomically(const QString& sourcePath, const QString& targetPath) {
  QFile source(sourcePath);
  QSaveFile target(targetPath);
  if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly))
    return false;
  while (!source.atEnd()) {
    const auto block = source.read(65536);
    if (block.isEmpty() || target.write(block) != block.size())
      return false;
  }
  return source.error() == QFileDevice::NoError && target.commit();
}

// What a failed publish needs to put the old inputs back.
struct PublishState {
  QDir destinationDir;
  QDir backupDir;
  QStringList isNew; // no file existed at the target, so rollback removes it rather than restoring it
  CommitFile commit;
};

// Puts back each replaced file and returns the names it could not restore, sorted.
QStringList restoreReplaced(const PublishState& state, const QStringList& replaced) {
  QStringList unrestored;
  for (const auto& name : replaced) {
    const auto target = state.destinationDir.filePath(name);
    const bool restored = state.isNew.contains(name)
                              ? QFile::remove(target)
                              : QFile::exists(state.backupDir.filePath(name)) &&
                                    state.commit(state.backupDir.filePath(name), target);
    if (!restored)
      unrestored << name;
  }
  unrestored.sort();
  return unrestored;
}

} // namespace

bool publishStagedFiles(const std::string& stagingDir, const std::string& destination,
                        std::string& errorMessage, const CommitFile& commitOverride) {
  const CommitFile commit = commitOverride ? commitOverride : CommitFile(commitFileAtomically);
  const QDir staging(QString::fromStdString(stagingDir));
  const QDir destinationDir(QString::fromStdString(destination));
  const auto files = staging.entryList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
  for (const auto& name : files) {
    const QFileInfo target(destinationDir.filePath(name));
    if (target.isDir() || target.isSymLink()) {
      errorMessage = "Cannot replace Simulation input " + name.toStdString();
      return false;
    }
  }
  // Copy each file that will be overwritten aside, so a failure part way can put it back. The backup lives in
  // its own temporary folder inside staging (removed on every exit), so it never touches the caller's files.
  const QTemporaryDir backup(staging.filePath(".backup-XXXXXX"));
  if (!backup.isValid()) {
    errorMessage = "Cannot publish Simulation input; Simulation input unchanged";
    return false;
  }
  const QDir backupDir(backup.path());
  QStringList isNew; // no file existed at the target, so rollback removes it rather than restoring it
  for (const auto& name : files) {
    const auto target = destinationDir.filePath(name);
    if (!QFile::exists(target))
      isNew << name;
    else if (!QFile::copy(target, backupDir.filePath(name))) {
      errorMessage = "Cannot back up Simulation input " + name.toStdString() + "; Simulation input unchanged";
      return false;
    }
  }
  const PublishState state{destinationDir, backupDir, isNew, commit};
  QStringList replaced;
  for (const auto& name : files) {
    if (!commit(staging.filePath(name), destinationDir.filePath(name))) {
      const auto unrestored = restoreReplaced(state, replaced);
      errorMessage = "Cannot publish Simulation input " + name.toStdString() + "; " +
                     (unrestored.isEmpty()
                          ? std::string("Simulation input unchanged")
                          : "Simulation input is mixed: " + unrestored.join(", ").toStdString() +
                                " (the other replaced files were restored)");
      return false;
    }
    replaced << name;
  }
  return true;
}

bool publishSimulationInput(const ProjectManager& pm, const Model::SimulationMesh& mesh,
                            const std::string& destination, std::string& errorMessage) {
  const QDir destinationDir(QString::fromStdString(destination));
  if (!destinationDir.exists()) {
    errorMessage = "Simulation input destination does not exist";
    return false;
  }
  QTemporaryDir staging(destinationDir.filePath(".vsaft-export-XXXXXX"));
  if (!staging.isValid()) {
    errorMessage = "Cannot create Simulation input staging directory";
    return false;
  }
  if (!writeSimulationInput(pm, mesh, staging.path().toStdString(), errorMessage))
    return false;
  return publishStagedFiles(staging.path().toStdString(), destination, errorMessage);
}

} // namespace Module

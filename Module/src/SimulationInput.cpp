#include "SimulationInput.h"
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
#include <algorithm>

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

// vsaft3.con lists these in the order the solver expects. output.dat and plot.dat are written by the solver.
constexpr const char* kControlList[] = {kGrid, kProblem, kSimulation, kSources, kTime, kMaterial, kObwell,
                                        kNode, kElement, kBoundary, kBc, "output.dat", "plot.dat"};

bool writeControlFile(const std::string& path, bool isForward, std::string& errorMessage) {
  QFile file(QString::fromStdString(path));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create vsaft3.con";
    return false;
  }
  QTextStream out(&file);
  out << (isForward ? 0 : 1) << "\n";
  for (const char* name : kControlList)
    out << name << "\n";
  return finishSimulationFile(out, file, errorMessage);
}

} // namespace

bool writeSimulationInput(const ProjectManager& pm, const Model::SimulationMesh& mesh,
                          const std::string& directory, std::string& errorMessage) {
  const auto& settings = pm.modelSettings();
  const bool isForward = settings.modelType() == Model::ModelSettings::ModelType::Forward;
  const bool hasTransport = settings.hasTransport();
  const auto path = [&](const char* name) { return directory + "/" + name; };

  if (!writeControlFile(path("vsaft3.con"), isForward, errorMessage))
    return false;

  const auto& grid = pm.gridData();
  const auto& materials = pm.materialData();
  const auto& stresses = pm.stressData();
  if (!grid.exportGridFile(path(kGrid), errorMessage, &mesh))
    return false;
  if (!grid.exportNodeFile(path(kNode), pm.initialConditionData(), errorMessage, &mesh))
    return false;
  // A forward run reads only material.dat, so random fields and per-cell overrides must go there as one row per element.
  const auto hasCellOverride = [&grid, &mesh] {
    return std::ranges::any_of(mesh.cells(), [&grid](const vtkIdType cell) { return grid.cellPropertyMask(cell).any(); });
  };
  const bool heterogeneous = isForward && (materials.hasRandomFieldInMesh(mesh) || hasCellOverride());
  const auto materialRows = materials.simulationMaterialRows(
      mesh, !isForward || heterogeneous,
      heterogeneous ? std::function<Model::HydroPropertySet(vtkIdType)>(
                          [&grid](const vtkIdType cell) { return grid.getCellProperties(static_cast<int>(cell)); })
                    : std::function<Model::HydroPropertySet(vtkIdType)>());
  if (!materials.exportElementFile(path(kElement), grid.grid(), mesh, materialRows, errorMessage))
    return false;
  if (!materials.exportMaterialFile(path(kMaterial), hasTransport, materialRows, errorMessage))
    return false;
  if (!settings.exportProblemFile(path(kProblem), errorMessage))
    return false;
  if (!settings.exportSimulationFile(path(kSimulation), errorMessage))
    return false;
  if (!stresses.exportBoundaryFiles(path(kBoundary), path(kBc), pm.bcData(), errorMessage, &mesh))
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

bool publishStagedFiles(const std::string& stagingDir, const std::string& destination,
                        std::string& errorMessage) {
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
  for (const auto& name : files) {
    QFile source(staging.filePath(name));
    QSaveFile target(destinationDir.filePath(name));
    if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly)) {
      errorMessage = "Cannot publish Simulation input " + name.toStdString() +
                     "; earlier files may already have been replaced";
      return false;
    }
    while (!source.atEnd()) {
      const auto block = source.read(65536);
      if (block.isEmpty() || target.write(block) != block.size()) {
        errorMessage = "Cannot write Simulation input " + name.toStdString() +
                       "; earlier files may already have been replaced";
        return false;
      }
    }
    if (source.error() != QFileDevice::NoError || !target.commit()) {
      errorMessage = "Cannot finish publishing Simulation input " + name.toStdString() +
                     "; earlier files may already have been replaced";
      return false;
    }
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

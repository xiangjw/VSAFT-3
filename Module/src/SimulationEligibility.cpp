#include "SimulationEligibility.h"
#include "CellProvenance.h"
#include "ProjectManager.h"
#include "SimulationMesh.h"
#include <QCoreApplication>
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

namespace Module {

SimulationEligibility assessSimulationInput(const ProjectManager& pm, const Model::SimulationMesh* given) {
  const auto tr = [](const char* text) { return QCoreApplication::translate("SimulationEligibility", text); };
  SimulationEligibility result;
  const auto& grid = pm.gridData();
  const auto& materials = pm.materialData();
  if (!grid.isValid()) {
    result.blocking << tr("Grid: ") + QString::fromStdString(grid.validationMessage());
    return result;
  }
  if (materials.materialCount() <= 0) {
    result.blocking << tr("The Project has no Material.");
    return result;
  }
  std::optional<Model::SimulationMesh> own;
  if (!given) given = &own.emplace(grid.grid(), materials);
  const auto& mesh = *given;
  if (mesh.cells().empty()) {
    result.blocking << tr("The Grid has no Cells assigned to a simulation Material.");
    return result;
  }

  const auto& settings = pm.modelSettings();
  const bool inverse = isInverseModel(settings);
  if (settings.usesTimeFile()) {
    const auto& time = pm.timeStepData();
    auto message = time.baseTimeSteppingMessage();
    if (message.empty() && settings.usesOutputControl()) message = time.outputControlMessage();
    if (!message.empty()) result.blocking << tr("Time stepping: ") + QString::fromStdString(message);
  }
  using Property = Model::HydroProperty;
  for (const auto* material : materials.representedSimulationMaterials(mesh, inverse)) {
    const auto saturated = material->getPropertyValue(Property::SaturatedContent);
    const auto residual = material->getPropertyValue(Property::ResidualContent);
    const auto maximum = std::min(1.0, material->getPropertyValue(Property::Porosity) + 0.1);
    if (!std::isfinite(saturated) || !std::isfinite(residual) || residual < 0 || saturated <= residual ||
        saturated > maximum) {
      result.advisory << tr("Material \"%1\" has saturated water content %2 and residual water content %3. "
                            "Use 0 ≤ residual < saturated ≤ %4 (porosity plus 0.10, capped at 1).")
                             .arg(QString::fromStdString(material->name()))
                             .arg(saturated).arg(residual).arg(maximum);
    }
  }

  if (inverse) {
    for (const auto& c : pm.stressData().monitoringNodeConflicts(pm.wellData(), grid, mesh)) {
      QStringList names;
      for (const auto& n : c.wellNames) names << QString("\"%1\"").arg(QString::fromStdString(n));
      result.blocking << tr("Stress \"%1\": monitoring wells %2 share Node %3. Move a well so each "
                            "monitoring well has its own Node.")
                             .arg(QString::fromStdString(c.stressName), names.join(", ")).arg(c.node);
    }
    // The solver also rejects one name on two nodes in a Stress.
    for (const auto& stress : pm.stressData().getAllStresses()) {
      std::map<std::string, int> seen;
      for (const auto& [wellId, assignment] : stress.wellAssignments) {
        const auto* well = pm.wellData().getWell(wellId);
        if (!well || !assignment.isMonitoring() || !assignment.isActive() || ++seen[well->name()] != 2) continue;
        result.blocking << tr("Stress \"%1\": more than one monitoring well is named \"%2\". "
                              "Rename the wells so each name is used once.")
                               .arg(QString::fromStdString(stress.name), QString::fromStdString(well->name()));
      }
    }
  }

  const auto boundaryCount = pm.stressData().exportBoundaryNodeCount(&mesh);
  if (boundaryCount < 3) {
    result.advisory << tr("The first Stress has %1 boundary-condition Nodes. "
                          "Assign boundary conditions to at least 3 Nodes connected to simulation Cells.")
                           .arg(boundaryCount);
  }
  return result;
}

} // namespace Module

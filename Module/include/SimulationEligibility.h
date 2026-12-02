#pragma once
#include "ModuleExport.h"
#include <QStringList>

namespace Model { class SimulationMesh; }

namespace Module {

class ProjectManager;

// Whether a Project can become Simulation input. Blocking reasons stop Run and export; advisory warnings
// can be ignored. Save shows both and still allows a draft.
struct SimulationEligibility {
  QStringList blocking;
  QStringList advisory;
  bool canRun() const { return blocking.isEmpty(); }
  QStringList all() const { return blocking + advisory; }
};

// Pass the mesh when the caller already built one for the same Project; otherwise one is built here.
MODULE_API SimulationEligibility assessSimulationInput(const ProjectManager& pm,
                                                       const Model::SimulationMesh* mesh = nullptr);

} // namespace Module

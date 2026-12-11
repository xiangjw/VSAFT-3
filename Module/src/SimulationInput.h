#pragma once
#include "ModuleExport.h"
#include <string>

namespace Model { class SimulationMesh; }

namespace Module {

class ProjectManager;

// The Input files for one Simulation: Project in, directory out. Owns the file names, the control file
// (vsaft3.con) that lists them, and which files each Simulation type needs. The result is the Input
// contract that SLE3D's check_input verifies (tst_input_contract). `directory` must exist; the caller
// decides how the files get published. The mesh is the one the Project's eligibility was assessed with.
bool writeSimulationInput(const ProjectManager& pm, const Model::SimulationMesh& mesh,
                          const std::string& directory, std::string& errorMessage);

// Publishes a Project's Input files into an existing `destination`: writes them to a staging directory
// inside it first (a write failure leaves existing inputs untouched), then replaces the files one by one.
// A failure in that last step can leave a mix of old and new files; the message says so.
bool publishSimulationInput(const ProjectManager& pm, const Model::SimulationMesh& mesh,
                            const std::string& destination, std::string& errorMessage);

// The replace step alone: copies every file in `stagingDir` over `destination`. Refuses up front if a
// target is a directory or symlink, so nothing is replaced in that case.
MODULE_API bool publishStagedFiles(const std::string& stagingDir, const std::string& destination,
                                   std::string& errorMessage);

} // namespace Module

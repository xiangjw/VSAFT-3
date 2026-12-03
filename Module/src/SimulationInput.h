#pragma once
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

} // namespace Module

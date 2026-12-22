#pragma once
#include "ModuleExport.h"
#include <QString>
#include <functional>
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
// A failure in that last step restores the replaced files, so the old inputs stay; if the restore also fails,
// the message names the files left mixed.
bool publishSimulationInput(const ProjectManager& pm, const Model::SimulationMesh& mesh,
                            const std::string& destination, std::string& errorMessage);

// The replace step alone: copies every file in `stagingDir` over `destination`. Refuses up front if a
// target is a directory or symlink. If a later replacement fails, the files already replaced are put back
// (new ones removed) and the message says "Simulation input unchanged"; if that restore fails too, it says
// "Simulation input is mixed: <files>" (sorted; the other replaced files were restored). The rollback is best
// effort: the restore can fail for the same reason as the replacement, it is not transactional across
// filesystems, and it cannot recover from the process ending between replacements. The file whose replacement
// failed is not touched again, which is safe only for a `commit` that leaves its target intact on failure.
// The backup copies live in a temporary folder inside `stagingDir` that is removed before returning.
// `commit` replaces one target with a source file (the seam tests use). An empty `commit` uses the
// production step, which replaces the target atomically per file.
using CommitFile = std::function<bool(const QString& source, const QString& target)>;
MODULE_API bool publishStagedFiles(const std::string& stagingDir, const std::string& destination,
                                   std::string& errorMessage, const CommitFile& commit = CommitFile());

} // namespace Module

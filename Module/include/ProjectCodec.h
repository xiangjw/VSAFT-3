#pragma once

#include "ModuleExport.h"
#include "BoundaryConditionData.h"
#include "GridData.h"
#include "HardData.h"
#include "InitialConditionData.h"
#include "MaterialData.h"
#include "ModelSettings.h"
#include "StressData.h"
#include "TimeStepData.h"
#include "WellData.h"
#include <memory>

class QDataStream;

namespace Module {

class ProjectManager;

// Everything a project body holds, decoded and validated but not yet part of the live Project. A default one is
// an empty Project (default Material 0, default Stress, default settings).
struct MODULE_API ProjectContents {
  ProjectContents();
  ~ProjectContents();
  std::unique_ptr<Model::GridData> gridData;
  std::unique_ptr<Model::MaterialData> materialData;
  std::unique_ptr<Model::BoundaryConditionData> bcData;
  std::unique_ptr<Model::TimeStepData> timeStepData;
  std::unique_ptr<Model::WellData> wellData;
  std::unique_ptr<Model::StressData> stressData;
  std::unique_ptr<Model::HardData> hardData;
  Model::ModelSettings modelSettings;
  Model::InitialConditionData initialConditionData;
  std::vector<std::string> notices; ///< data the decoder dropped to load an older file, one entry each; empty when none
};

// The project body format. Section order and checks live here and nowhere else.
// Sets WriteFailed for invalid project data and fills whyNot when a specific reason is available.
MODULE_API void encodeProject(QDataStream& ds, const ProjectManager& project, std::string* whyNot = nullptr);
// Null when the stream is bad, truncated or inconsistent. The device must be random-access.
// On a refusal with a reason for the user (a Well series breaking its rule), *whyNot gets it; otherwise it is empty.
MODULE_API std::unique_ptr<ProjectContents> decodeProject(QDataStream& ds, std::string* whyNot = nullptr);

// Shared with ProjectManager: the mesh and the material-derived cell values.
bool rebuildGridMesh(Model::GridData& grid);
MODULE_API void refreshCellProperties(Model::GridData& grid, const Model::MaterialData& materials, bool inverse);

} // namespace Module

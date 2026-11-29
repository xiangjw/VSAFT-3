#pragma once

#include "MaterialData.h"

namespace Module {

// Load samples by refined id. Grid history passes the base id to preserve inherited samples.
inline void refreshAssignedCellProperties(Model::HydroPropertySet& properties, const Model::MaterialData& materials,
                                          const int sampleId, const int materialId, const bool inverse) {
  if (materialId != 0) {
    properties = materials.getCellProperties(sampleId, materialId, inverse);
  }
}

} // namespace Module

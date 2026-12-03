#pragma once

// Cell property provenance: a Cell's effective value is its base value (Material default for the sample, or the
// built-in default when unassigned) plus an explicit override per property. This header is the only place that
// decides which properties are overridden, so save, load, undo/redo, Material edits and grid edits agree.
//
// One rule each:
//  - Overridden: the explicit mask bit is set, or the value is not bit-identical to the base value.
//  - NaN: compared bitwise, so a NaN equal to a NaN base is inherited, never overridden.
//  - Inverse model: the base value comes from MaterialData with the inverse flag; use isInverseModel() for it.

#include "GridData.h"
#include "MaterialData.h"
#include "ModelSettings.h"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <vector>

namespace Module {

inline bool isInverseModel(const Model::ModelSettings& settings) {
  return settings.modelType() == Model::ModelSettings::ModelType::Inverse;
}

inline bool sameProperty(const Model::RandomValue& a, const Model::RandomValue& b) {
  const auto bits = [](double value) { return std::bit_cast<std::uint64_t>(value); };
  return a.isRandom == b.isRandom && bits(a.mean) == bits(b.mean) && bits(a.variance) == bits(b.variance) &&
         a.seed == b.seed && a.covarianceType == b.covarianceType && a.property == b.property &&
         bits(a.correlationScaleX) == bits(b.correlationScaleX) &&
         bits(a.correlationScaleY) == bits(b.correlationScaleY) &&
         bits(a.correlationScaleZ) == bits(b.correlationScaleZ);
}

inline bool sameProperties(const Model::HydroPropertySet& a, const Model::HydroPropertySet& b) {
  return std::ranges::equal(a.properties, b.properties, sameProperty);
}

// Base value of a cell: the Material's value for the sample, or the built-in default when unassigned.
inline Model::HydroPropertySet baseProperties(const Model::MaterialData& materials, const int sampleId,
                                              const int materialId, const bool inverse) {
  return materialId == 0 ? Model::HydroPropertySet{} : materials.getCellProperties(sampleId, materialId, inverse);
}

// Resets `properties` to the base value (unassigned cells are left alone: their value is their own).
inline void applyBaseProperties(Model::HydroPropertySet& properties, const Model::MaterialData& materials,
                                const int sampleId, const int materialId, const bool inverse) {
  if (materialId != 0) {
    properties = materials.getCellProperties(sampleId, materialId, inverse);
  }
}

// Which properties of `actual` are overridden relative to `base`.
inline Model::CellPropertyMask overriddenProperties(const Model::HydroPropertySet& actual,
                                                    Model::CellPropertyMask explicitMask,
                                                    const Model::HydroPropertySet& base) {
  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    explicitMask[i] = explicitMask[i] || !sameProperty(actual.properties[i], base.properties[i]);
  }
  return explicitMask;
}

// To restore a cell: an unassigned cell has no base to inherit from, so every property is its own.
inline Model::CellPropertyMask overriddenProperties(const Model::HydroPropertySet& actual,
                                                    const Model::CellPropertyMask& explicitMask,
                                                    const Model::MaterialData& materials, const int sampleId,
                                                    const int materialId, const bool inverse) {
  if (materialId == 0) return Model::CellPropertyMask{}.set();
  return overriddenProperties(actual, explicitMask, baseProperties(materials, sampleId, materialId, inverse));
}

// A hand edit made `previous` into `edited`: the changed properties become explicit.
inline Model::CellPropertyMask editedProperties(const Model::HydroPropertySet& previous,
                                                const Model::HydroPropertySet& edited,
                                                Model::CellPropertyMask explicitMask) {
  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    if (!sameProperty(previous.properties[i], edited.properties[i])) explicitMask.set(i);
  }
  return explicitMask;
}

// Puts the saved value back for every property in `overridden`.
inline void restoreOverrides(Model::HydroPropertySet& properties, const Model::HydroPropertySet& saved,
                             const Model::CellPropertyMask& overridden) {
  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    if (overridden[i]) {
      properties.properties[i] = saved.properties[i];
    }
  }
}

// Writing a Cell from its Material has two named rules. Both return the value; the caller writes it, because
// snapshot restore writes into a saved span and map, not the live grid.

struct CellValue {
  Model::HydroPropertySet properties;
  Model::CellPropertyMask mask;
};

// Reset to Material, clear mask: assignment and project load. The Material's value, no overrides.
inline CellValue resetToMaterial(const Model::MaterialData& materials, const int sampleId, const int materialId,
                                 const bool inverse) {
  return {materials.getCellProperties(sampleId, materialId, inverse), {}};
}

// Inherit, keep overrides: undo and Material edits. Starts from `start` (kept for an unassigned cell), takes the
// Material's value, then puts back `saved` for every property in `overridden`. The caller owns the mask.
inline Model::HydroPropertySet inheritMaterial(Model::HydroPropertySet start, const Model::HydroPropertySet& saved,
                                               const Model::CellPropertyMask& overridden,
                                               const Model::MaterialData& materials, const int sampleId,
                                               const int materialId, const bool inverse) {
  applyBaseProperties(start, materials, sampleId, materialId, inverse);
  restoreOverrides(start, saved, overridden);
  return start;
}

} // namespace Module

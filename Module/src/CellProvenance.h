#pragma once

// Cell property provenance: a Cell's effective value is its base value (Material default for the sample, or the
// built-in default when unassigned) plus an explicit override per property. This header is the only place that
// decides which properties are overridden, so save, load, undo/redo, Material edits and grid edits agree.
//
// One rule each:
//  - Overridden: the explicit mask bit is set, or the value is not bit-identical to the base value.
//  - NaN: compared bitwise, so a NaN equal to a NaN base is inherited, never overridden.
//  - Inverse model: the base value comes from MaterialData with the inverse flag; CellBase carries the flag.

#include "BaseCellMap.h"
#include "GridData.h"
#include "MaterialData.h"
#include "ModelSettings.h"
#include <algorithm>
#include <bit>
#include <ranges>
#include <cstdint>
#include <utility>
#include <vector>

namespace Module {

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

// Which properties of `actual` are overridden relative to `base`.
inline Model::CellPropertyMask overriddenProperties(const Model::HydroPropertySet& actual,
                                                    Model::CellPropertyMask explicitMask,
                                                    const Model::HydroPropertySet& base) {
  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    explicitMask[i] = explicitMask[i] || !sameProperty(actual.properties[i], base.properties[i]);
  }
  return explicitMask;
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

struct CellValue {
  Model::HydroPropertySet properties;
  Model::CellPropertyMask mask;
};

// Where a Cell's base value comes from: the Material, the Cell's sample (its unrefined ancestor) and the inverse
// flag. Build one per batch; no caller reads isInverse() or the base cell map for provenance itself.
// Every method returns the value and the caller writes it, because snapshot restore writes into a saved span and
// map, not the live grid.
class CellBase {
public:
  using Refinement = std::vector<unsigned char>[3];

  // The live project: the grid's current refinement.
  static CellBase live(const Model::GridData& grid, const Model::MaterialData& materials,
                       const Model::ModelSettings& settings) {
    return CellBase(materials, grid.baseCellMap(), settings.isInverse());
  }

  // A saved grid state: the refinement it was captured with, not the live one.
  static CellBase snapshot(const Model::MaterialData& materials, const Refinement& refinement,
                           const Model::ModelSettings& settings) {
    return CellBase(materials, Model::BaseCellMap(refinement), settings.isInverse());
  }

  // Base value: the Material's value for the sample, or the built-in default when unassigned.
  Model::HydroPropertySet baseProperties(const long cellId, const int materialId) const {
    return materialId == 0 ? Model::HydroPropertySet{} : materials_->getCellProperties(sample(cellId), materialId, inverse_);
  }

  // Which properties of `actual` are overridden. An unassigned cell has no base to inherit from, so every
  // property is its own.
  Model::CellPropertyMask overridden(const Model::HydroPropertySet& actual, const Model::CellPropertyMask& explicitMask,
                                     const long cellId, const int materialId) const {
    if (materialId == 0) return Model::CellPropertyMask{}.set();
    return overriddenProperties(actual, explicitMask, baseProperties(cellId, materialId));
  }

  // Reset to Material, clear mask: assignment and project load. The Material's value, no overrides.
  CellValue resetToMaterial(const long cellId, const int materialId) const {
    return {materials_->getCellProperties(sample(cellId), materialId, inverse_), {}};
  }

  // Inherit, keep overrides: undo and Material edits. Starts from `start` (kept for an unassigned cell), takes the
  // Material's value, then puts back `saved` for every property in `overriddenMask`. The caller owns the mask.
  Model::HydroPropertySet inheritMaterial(Model::HydroPropertySet start, const Model::HydroPropertySet& saved,
                                          const Model::CellPropertyMask& overriddenMask, const long cellId,
                                          const int materialId) const {
    applyBase(start, cellId, materialId);
    restoreOverrides(start, saved, overriddenMask);
    return start;
  }

private:
  // Resets `properties` to the base value (an unassigned cell is left alone: its value is its own).
  void applyBase(Model::HydroPropertySet& properties, const long cellId, const int materialId) const {
    if (materialId != 0) properties = baseProperties(cellId, materialId);
  }

  CellBase(const Model::MaterialData& materials, Model::BaseCellMap baseCell, const bool inverse)
    : materials_(&materials), baseCell_(std::move(baseCell)), inverse_(inverse) {}

  int sample(const long cellId) const { return static_cast<int>(baseCell_(cellId)); }

  const Model::MaterialData* materials_;
  Model::BaseCellMap baseCell_;
  bool inverse_;
};

// Writes the Material value to each cell in `cells` that has a Material, through CellBase, so the reset and
// inherit rules above stay in one place. Unassigned cells keep their stored value.
// Reset: clears the overrides (assignment, project load, the forward-model refresh).
inline void resetCellsToMaterial(Model::GridData& grid, const Model::MaterialData& materials,
                                 const Model::ModelSettings& settings, const std::ranges::input_range auto& cells) {
  const auto base = CellBase::live(grid, materials, settings);
  for (const long cellId : cells) {
    const int materialId = materials.getCellMaterialId(cellId);
    if (materialId == 0) continue;
    const auto cell = base.resetToMaterial(cellId, materialId);
    grid.setCell(static_cast<int>(cellId), cell.properties, cell.mask);
  }
}

// Inherit: takes the Material value and keeps explicit overrides (Material edits, model type change).
inline void inheritCellsFromMaterial(Model::GridData& grid, const Model::MaterialData& materials,
                                     const Model::ModelSettings& settings, const std::ranges::input_range auto& cells) {
  const auto base = CellBase::live(grid, materials, settings);
  for (const long cellId : cells) {
    const int materialId = materials.getCellMaterialId(cellId);
    if (materialId == 0) continue;
    grid.setCellProperties(
        static_cast<int>(cellId),
        base.inheritMaterial({}, grid.cellProperties()[cellId], grid.cellPropertyMask(cellId), cellId, materialId));
  }
}

} // namespace Module

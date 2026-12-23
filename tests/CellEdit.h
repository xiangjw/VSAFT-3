#pragma once

// Test-only hand edits of one cell's hydraulic properties. The product has no such edit (cell values change through
// material assignment, material edit, undo and project load), but several tests need an explicit override, and a
// cell write that is not undoable and marks the project dirty. These write straight to the grid.

#include "../Module/src/CellProvenance.h"
#include "ProjectManager.h"

namespace CellEdit {
namespace detail {

// A hand edit made `previous` into `edited`: the changed properties become explicit.
inline Model::CellPropertyMask editedProperties(const Model::HydroPropertySet& previous,
                                                const Model::HydroPropertySet& edited,
                                                Model::CellPropertyMask explicitMask) {
  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    if (!Module::sameProperty(previous.properties[i], edited.properties[i])) explicitMask.set(i);
  }
  return explicitMask;
}

// The raw grid write, plus the dirty flag and the view refresh a product edit would trigger.
inline void commit(Module::ProjectManager& pm, const long cellId, const Model::HydroPropertySet& properties,
                   const Model::CellPropertyMask& mask) {
  auto& grid = pm.gridData();
  grid.setCell(static_cast<int>(cellId), properties, mask);
  pm.markDirty();
  emit grid.cellPropertiesChanged();
}

} // namespace detail

// Sets one property and makes it an explicit override.
inline void setProperty(Module::ProjectManager& pm, const long cellId, const Model::HydroProperty property,
                        const double value) {
  auto& grid = pm.gridData();
  auto properties = grid.getCellProperties(static_cast<int>(cellId));
  properties.setValue(property, value);
  auto mask = grid.cellPropertyMask(cellId);
  mask.set(static_cast<size_t>(property));
  detail::commit(pm, cellId, properties, mask);
}

// Replaces all properties; each one that differs from the stored value becomes an explicit override.
inline void setProperties(Module::ProjectManager& pm, const long cellId, const Model::HydroPropertySet& properties) {
  auto& grid = pm.gridData();
  const auto previous = grid.getCellProperties(static_cast<int>(cellId));
  detail::commit(pm, cellId, properties, detail::editedProperties(previous, properties, grid.cellPropertyMask(cellId)));
}

} // namespace CellEdit

#include "MaterialLegendPanel.h"
#include <unordered_map>
#include "LegendItemWidget.h"

MaterialLegendPanel::MaterialLegendPanel(QWidget* parent) : BaseLegendPanel("Materials", parent) {
  connect(this, &BaseLegendPanel::itemColorChanged, this, &MaterialLegendPanel::materialColorChanged);
  connect(this, &BaseLegendPanel::itemVisibilityChanged, this, &MaterialLegendPanel::materialVisibilityChanged);
}

void MaterialLegendPanel::setMaterials(const std::vector<Model::MaterialDefinition>& materials) {
  clear();

  // FIRST: Add "Not Used" material (ID 0) - system material
  addLegendItem(0, "Not Used", QColor(128, 128, 128), true);

  // THEN: Add user-defined materials
  for (const auto& material : materials) {
    addLegendItem(material.id(), QString::fromStdString(material.name()), material.color(), true);
  }
}

void MaterialLegendPanel::updateMaterialUsage(const std::unordered_map<long, int>& cellMaterialMap) {
  // Count cells for each material (including ID 0 "Not Used")
  std::unordered_map<int, int> materialCellCount;

  for (const auto& [cellId, materialId] : cellMaterialMap) {
    materialCellCount[materialId]++;
  }

  // Update counts in legend items using protected accessor
  for (int materialId : getAllItemIds()) {
    LegendItemWidget* item = getItem(materialId);
    if (!item)
      continue;

    int count = materialCellCount[materialId];
    item->updateCount(count);

    // Optionally gray out unused materials (except "Not Used" which shows unassigned cells)
    if (materialId != 0 && count == 0) {
      item->setEnabled(false);  // Visually indicate unused
    } else {
      item->setEnabled(true);
    }
  }
}

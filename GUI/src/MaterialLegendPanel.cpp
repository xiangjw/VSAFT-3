#include "MaterialLegendPanel.h"
#include <unordered_map>
#include "LegendItemWidget.h"

MaterialLegendPanel::MaterialLegendPanel(QWidget* parent)
    : BaseLegendPanel("Materials", parent) {
    
    // Forward base class signals to material-specific signals
    connect(this, &BaseLegendPanel::itemColorChanged, 
            this, &MaterialLegendPanel::materialColorChanged);
    connect(this, &BaseLegendPanel::itemVisibilityChanged, 
            this, &MaterialLegendPanel::materialVisibilityChanged);
    connect(this, &BaseLegendPanel::itemVisibilityChanged, this, &MaterialLegendPanel::onItemVisibilityChanged);
}

void MaterialLegendPanel::onItemVisibilityChanged(int materialId, bool visible) {
  emit materialVisibilityChanged(materialId, visible);
}
  void MaterialLegendPanel::setMaterials(const std::vector<Model::MaterialDefinition>& materials) {
    clear();
    
    for (const auto& mat : materials) {
        if (mat.id() == 0) continue;  // Skip "Not_Used"
        
        addLegendItem(mat.id(), QString::fromStdString(mat.name()), mat.color(), true);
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

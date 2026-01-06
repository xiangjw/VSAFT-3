#include "MaterialLegendPanel.h"
#include "LegendItemWidget.h"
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

QMap<int, bool> MaterialLegendPanel::getVisibilityStates() const {
  QMap<int, bool> states;

  const auto& items = getItems();
  for (auto it = items.constBegin(); it != items.constEnd(); ++it) {
    int materialId = it.key();
    LegendItemWidget* item = it.value();
    if (item) {
      states[materialId] = item->isChecked();
    }
  }
  return states;
}

// ✅ ADD: Set visibility states
void MaterialLegendPanel::setVisibilityStates(const QMap<int, bool>& states) {
  const auto& items = getItems();

  for (auto it = items.constBegin(); it != items.constEnd(); ++it) {
    int materialId = it.key();
    LegendItemWidget* item = it.value();
    if (item && states.contains(materialId)) {
      item->blockSignals(true);
      item->setChecked(states[materialId]);
      item->blockSignals(false);
    }
  }
}
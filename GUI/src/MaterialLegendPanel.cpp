#include "MaterialLegendPanel.h"
#include "LegendItemWidget.h"
#include "Types.h"

MaterialLegendPanel::MaterialLegendPanel(QWidget* parent)
  : BaseLegendPanel("Materials", parent) {

  // Forward base class signals to material-specific signals
  connect(this, &BaseLegendPanel::itemColorChanged,
          this, &MaterialLegendPanel::materialColorChanged);
  connect(this, &BaseLegendPanel::itemVisibilityChanged,
          this, &MaterialLegendPanel::materialVisibilityChanged);
  connect(this, &BaseLegendPanel::itemVisibilityChanged, this, &MaterialLegendPanel::onItemVisibilityChanged);
}

void MaterialLegendPanel::onItemVisibilityChanged(const int materialId, const bool visible) {
  emit materialVisibilityChanged(materialId, visible);
}

void MaterialLegendPanel::setMaterials(const std::vector<Model::MaterialDefinition>& materials,
                                       const bool keepVisibility) {
  const QMap<int, bool> kept = keepVisibility ? getVisibilityStates() : QMap<int, bool>();
  clear();

  for (const auto& mat : materials) {
    if (mat.id() == 0)
      continue; // Skip "Not_Used"

    addLegendItem(mat.id(), QString::fromStdString(mat.name()), ColorUtils::materialDisplayColor(mat.id(), mat.color()),
                  kept.value(mat.id(), true)); // new ids start checked
  }
}

QMap<int, bool> MaterialLegendPanel::getVisibilityStates() const {
  QMap<int, bool> states;

  const auto& items = getItems();
  for (auto it = items.constBegin(); it != items.constEnd(); ++it) {
    int materialId = it.key();
    if (LegendItemWidget* item = it.value()) {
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
  updateAllCheckBoxState();
}

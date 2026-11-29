#include "BoundaryLegendPanel.h"
#include "LegendItemWidget.h"
#include "Types.h"

BoundaryLegendPanel::BoundaryLegendPanel(QWidget* parent)
  : BaseLegendPanel("Boundary Conditions", parent) {
  connect(this, &BaseLegendPanel::itemColorChanged,
          this, &BoundaryLegendPanel::bcColorChanged);
  connect(this, &BaseLegendPanel::itemVisibilityChanged,
          this, &BoundaryLegendPanel::bcVisibilityChanged);
  connect(this, &BaseLegendPanel::itemVisibilityChanged, this, &BoundaryLegendPanel::boundaryVisibilityChanged);
}

void BoundaryLegendPanel::setBoundaryConditions(const std::vector<Model::BoundaryCondition>& bcs, const bool keepVisibility) {
  const auto visibility = keepVisibility ? getVisibilityStates() : QMap<int, bool>();
  clear();

  for (const auto& bc : bcs) {
    // Get BC type string for display
    QString typeStr = QString::fromStdString(Model::bcTypeToString(bc.getType()));
    QString displayName = QString::fromStdString(bc.getName()) + " (" + typeStr + ")";

    // Get BC color
    unsigned char r, g, b;
    bc.getColor(r, g, b);
    const QColor color = ColorUtils::boundaryDisplayColor(QColor(r, g, b));

    // Add to legend
    addLegendItem(bc.getId(), displayName, color, visibility.value(bc.getId(), true));
  }
}

// ✅ ADD: Get visibility states
QMap<int, bool> BoundaryLegendPanel::getVisibilityStates() const {
  QMap<int, bool> states;

  const auto& items = getItems();
  for (auto it = items.constBegin(); it != items.constEnd(); ++it) {
    int bcId = it.key();
    if (LegendItemWidget* item = it.value()) {
      states[bcId] = item->isChecked();
    }
  }
  return states;
}

// ✅ ADD: Set visibility states
void BoundaryLegendPanel::setVisibilityStates(const QMap<int, bool>& states) {
  const auto& items = getItems();

  for (auto it = items.constBegin(); it != items.constEnd(); ++it) {
    int bcId = it.key();
    LegendItemWidget* item = it.value();
    if (item && states.contains(bcId)) {
      item->blockSignals(true);
      item->setChecked(states[bcId]);
      item->blockSignals(false);
    }
  }
  updateAllCheckBoxState();
}

#include "BoundaryLegendPanel.h"

BoundaryLegendPanel::BoundaryLegendPanel(QWidget* parent)
    : BaseLegendPanel("Boundary Conditions", parent)
{
    connect(this, &BaseLegendPanel::itemColorChanged,
            this, &BoundaryLegendPanel::bcColorChanged);
    connect(this, &BaseLegendPanel::itemVisibilityChanged,
            this, &BoundaryLegendPanel::bcVisibilityChanged);
}

void BoundaryLegendPanel::setBoundaryConditions(const std::vector<Model::BoundaryConditionDefinition>& bcs) {
    clear();
    
    for (const auto& bc : bcs) {
        QString typeStr = bc.isFlux ? " (Flux)" : " (Head)";
        QString displayName = QString::fromStdString(bc.name) + typeStr;
        addLegendItem(bc.id, displayName, bc.color, true);
    }
}

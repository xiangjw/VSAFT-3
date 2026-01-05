#include "BoundaryLegendPanel.h"

BoundaryLegendPanel::BoundaryLegendPanel(QWidget* parent)
    : BaseLegendPanel("Boundary Conditions", parent)
{
    connect(this, &BaseLegendPanel::itemColorChanged,
            this, &BoundaryLegendPanel::bcColorChanged);
    connect(this, &BaseLegendPanel::itemVisibilityChanged,
            this, &BoundaryLegendPanel::bcVisibilityChanged);
    connect(this, &BaseLegendPanel::itemVisibilityChanged, this, &BoundaryLegendPanel::boundaryVisibilityChanged);
}

void BoundaryLegendPanel::setBoundaryConditions(const std::vector<Model::BoundaryCondition>& bcs) {
    clear();
    
    for (const auto& bc : bcs) {
        // Get BC type string for display
        QString typeStr = QString::fromStdString(Model::bcTypeToString(bc.getType()));
        QString displayName = QString::fromStdString(bc.getName()) + " (" + typeStr + ")";
        
        // Get BC color
        unsigned char r, g, b;
        bc.getColor(r, g, b);
        QColor color(r, g, b);
        
        // Add to legend
        addLegendItem(bc.getId(), displayName, color, true);
    }
}

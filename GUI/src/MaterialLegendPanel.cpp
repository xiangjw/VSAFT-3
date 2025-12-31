#include "MaterialLegendPanel.h"

MaterialLegendPanel::MaterialLegendPanel(QWidget* parent)
    : BaseLegendPanel("Materials", parent)
{
    connect(this, &BaseLegendPanel::itemColorChanged,
            this, &MaterialLegendPanel::materialColorChanged);
    connect(this, &BaseLegendPanel::itemVisibilityChanged,
            this, &MaterialLegendPanel::materialVisibilityChanged);
}

void MaterialLegendPanel::setMaterials(const std::vector<MaterialDef>& materials) {
    clear();
    
    for (const auto& material : materials) {
        addLegendItem(material.id, material.name, material.color, true);
    }
}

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


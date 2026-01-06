#pragma once

#include "BaseLegendPanel.h"
#include "Types.h"
#include <vector>
#include <unordered_map>
#include "MaterialDefinition.h" 
/**
 * @brief Material legend panel
 * Displays material zones with colors and visibility toggles
 */
class MaterialLegendPanel : public BaseLegendPanel {
    Q_OBJECT

public:
    explicit MaterialLegendPanel(QWidget* parent = nullptr);
    
    void setMaterials(const std::vector<Model::MaterialDefinition>& materials);
    QMap<int, bool> getVisibilityStates() const;
    void setVisibilityStates(const QMap<int, bool>& states);
    /**
     * @brief Update material usage counts from cell assignments
     * @param cellMaterialMap Map of cell ID -> material ID
     */
    //void updateMaterialUsage(const std::unordered_map<long, int>& cellMaterialMap);

signals:
    void materialColorChanged(int materialId, QColor color);
    void materialVisibilityChanged(int materialId, bool visible);

private slots : 
    void onItemVisibilityChanged(int materialId, bool visible);
};

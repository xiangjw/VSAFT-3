#pragma once

#include "BaseLegendPanel.h"
#include "Types.h"
#include <vector>

/**
 * @brief Material legend panel
 * Displays material zones with colors and visibility toggles
 */
class MaterialLegendPanel : public BaseLegendPanel {
    Q_OBJECT

public:
    explicit MaterialLegendPanel(QWidget* parent = nullptr);
    
    void setMaterials(const std::vector<MaterialDef>& materials);

signals:
    void materialColorChanged(int materialId, QColor color);
    void materialVisibilityChanged(int materialId, bool visible);
};

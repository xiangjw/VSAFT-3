#pragma once

#include "BaseLegendPanel.h"
#include "BoundaryConditionData.h"
#include <vector>

/**
 * @brief Boundary condition legend panel
 * Displays BCs with colors and visibility toggles
 */
class BoundaryLegendPanel : public BaseLegendPanel {
    Q_OBJECT

public:
    explicit BoundaryLegendPanel(QWidget* parent = nullptr);
    
    void setBoundaryConditions(const std::vector<Model::BoundaryConditionDefinition>& bcs);

signals:
    void bcColorChanged(int bcId, QColor color);
    void bcVisibilityChanged(int bcId, bool visible);
};

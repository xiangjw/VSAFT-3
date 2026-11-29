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

  // Updated to use BoundaryCondition instead of BoundaryConditionDefinition
  // keepVisibility: an edit within the project keeps hidden BCs hidden (by id); false for a new or
  // loaded project, which starts all visible (saved states arrive through setVisibilityStates).
  void setBoundaryConditions(const std::vector<Model::BoundaryCondition>& bcs, bool keepVisibility);
  QMap<int, bool> getVisibilityStates() const;
  void setVisibilityStates(const QMap<int, bool>& states);
signals:
  void bcColorChanged(int bcId, QColor color);
  void bcVisibilityChanged(int bcId, bool visible);
  void boundaryVisibilityChanged(int bcId, bool visible);
};
#pragma once

#include "BaseLegendPanel.h"
#include <vector>
#include "MaterialDefinition.h"
/**
 * @brief Material legend panel
 * Displays material zones with colors and visibility toggles
 */
class MaterialLegendPanel : public BaseLegendPanel {
  Q_OBJECT

public:
  explicit MaterialLegendPanel(QWidget* parent = nullptr);

  // keepVisibility: ids that survive keep their checked state (a material edit); false checks every row
  // (a new or replaced project, whose saved states arrive through setVisibilityStates).
  void setMaterials(const std::vector<Model::MaterialDefinition>& materials, bool keepVisibility);
  QMap<int, bool> getVisibilityStates() const;
  void setVisibilityStates(const QMap<int, bool>& states) const;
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
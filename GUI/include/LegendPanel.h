#pragma once

#include "BoundaryConditionData.h"
#include "MaterialDefinition.h"
#include <vector>
#include "PropertyLegendWidget.h"
class MaterialLegendPanel;
class BoundaryLegendPanel;
class WellLegendPanel;


/**
 * @brief Main legend panel container
 * Contains sub-panels for materials, boundary conditions, and wells
 */
class LegendPanel : public QWidget {
  Q_OBJECT

public:
  explicit LegendPanel(QWidget* parent = nullptr);
  ~LegendPanel() override = default;

  /**
   * @brief Update material legend items
   * @param materials User-defined materials (ID 0 "Not Used" is added automatically)
   * @param keepVisibility true after a material edit (hidden materials stay hidden); false for a new or
   *        replaced project (everything visible; load then applies its saved states)
   */
  void setMaterials(const std::vector<Model::MaterialDefinition>& materials, bool keepVisibility);

  /**
   * @brief Update boundary condition legend items
   * @param bcs Boundary condition definitions from Model namespace
   */
  void setBoundaryConditions(const std::vector<Model::BoundaryCondition>& bcs, bool keepVisibility);

  void updateWellCounts(int notAssigned, int pumping, int monitoring, int both) const;
  /// Count wells by role in the current stress period and show the counts.
  void refreshWellCounts() const;
  QMap<int, bool> getMaterialVisibilityStates() const;
  void setMaterialVisibilityStates(const QMap<int, bool>& states);

  QMap<int, bool> getBCVisibilityStates() const;
  void setBCVisibilityStates(const QMap<int, bool>& states);

  QMap<QString, bool> getWellTypeVisibilityStates() const;
  void setWellTypeVisibilityStates(const QMap<QString, bool>& states) const;

signals:
  // Visibility signals (for VTK view)
  void materialVisibilityChanged(int materialId, bool visible);
  /// The legend was rebuilt or restored: the renderer must replace its whole visibility map with these checkbox states.
  void materialVisibilityReset(const QMap<int, bool>& states);
  void boundaryVisibilityChanged(int bcId, bool visible);
  void boundaryVisibilityReset(const QMap<int, bool>& states); // complete map; the viewport replaces its own
  void wellVisibilityChanged(int wellId, bool visible);
  void wellTypeVisibilityChanged(const QString& wellType, bool visible); // ✅ ADD: Well type visibility

  // Forward material color change signal
  void materialColorChanged(int materialId, QColor color);
  void boundaryColorChanged(int bcId, QColor color);

private:
  MaterialLegendPanel* materialLegend_{nullptr};
  BoundaryLegendPanel* bcLegend_{nullptr};
  WellLegendPanel* wellLegend_{nullptr};

};

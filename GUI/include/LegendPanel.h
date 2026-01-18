#pragma once

#include <QWidget>
#include "Types.h"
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
   */
  void setMaterials(const std::vector<Model::MaterialDefinition>& materials);

  /**
   * @brief Update boundary condition legend items
   * @param bcs Boundary condition definitions from Model namespace
   */
  void setBoundaryConditions(const std::vector<Model::BoundaryCondition>& bcs);

  void updateWellCounts(int notAssigned, int pumping, int monitoring, int both);
  QMap<int, bool> getMaterialVisibilityStates() const;
  void setMaterialVisibilityStates(const QMap<int, bool>& states);

  QMap<int, bool> getBCVisibilityStates() const;
  void setBCVisibilityStates(const QMap<int, bool>& states);

  QMap<QString, bool> getWellTypeVisibilityStates() const;
  void setWellTypeVisibilityStates(const QMap<QString, bool>& states);

  void setPropertyLegendVisible(bool visible);
  void updatePropertyLegend(const QString& propertyName, double minValue, double maxValue);

signals:
  // Visibility signals (for VTK view)
  void materialVisibilityChanged(int materialId, bool visible);
  void boundaryVisibilityChanged(int bcId, bool visible);
  void wellVisibilityChanged(int wellId, bool visible);
  void wellTypeVisibilityChanged(const QString& wellType, bool visible); // ✅ ADD: Well type visibility

  // Forward material color change signal
  void materialColorChanged(int materialId, QColor color);
  void propertyLegendSettingsChanged(double minValue, double maxValue, int intervals, bool logScale);
private:
  MaterialLegendPanel* materialLegend_{nullptr};
  BoundaryLegendPanel* bcLegend_{nullptr};
  WellLegendPanel* wellLegend_{nullptr};
  PropertyLegendWidget* propertyLegendWidget_{nullptr};  // ✅ ADD: Property legend widget
};
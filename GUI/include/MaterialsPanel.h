#pragma once

#include <QGroupBox>
#include <unordered_map>
#include "Types.h"
#include "MaterialDefinition.h"

class QComboBox;
class QTableWidget;
class QTableWidgetItem;
class QPushButton;
class QLabel;
class ProjectRefreshNotifier;

/**
 * @brief Enhanced Materials panel with properties display
 * Shows materials list with usage statistics and allows property viewing
 * 
 * ✅ ARCHITECTURE: Panel queries MaterialData through ProjectManager
 * Does NOT hold direct reference to materials vector
 * Uses Module API for all data modifications
 */
class MaterialsPanel : public QWidget {
  Q_OBJECT

public:
  explicit MaterialsPanel(QWidget* parent = nullptr, ProjectRefreshNotifier* refreshNotifier = nullptr); //  CHANGED: Removed materials parameter
  ~MaterialsPanel() override = default;

  void updateMaterialUsage(const std::unordered_map<long, int>& cellMaterialMap) const;
  void updateMaterialsList() const; // Public so MainWindow can call it
  void refreshFromProject();

  // Fill the quick-assign combo with the materials (Not_Used first), keeping the selection or defaulting to Material1
  static void populateAssignCombo(QComboBox* combo);

signals:
  //  KEEP: View-only signal (doesn't modify data)
  void signalMaterialSelected(int id, double Kx, double Ky, double Kz, double Ss);

private slots:
  void onMaterialSelectionChanged();
  void onMaterialCellClicked(int row, int column);
  void onMaterialCellDoubleClicked(int row, int column);
  void onAddMaterial();
  void onRemoveMaterial();
  void onDefineMaterial();
  void onMaterialNameChanged(QTableWidgetItem* item);

private:
  void setupUI();
  void updateButtons() const; // Delete/Edit follow the table's live selection

  // ID of the selected row, or -1; read from the table so a rebuild can never leave it stale
  int selectedMaterialId() const;

  QGroupBox* materialsGroup_{nullptr};
  QTableWidget* tblMaterials_{nullptr};
  QPushButton* btnRemove_{nullptr};
  QPushButton* btnDefine_{nullptr};
  QPushButton* btnAdd_{nullptr};
};

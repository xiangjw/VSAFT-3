#pragma once

#include <QTableWidget>
#include <QPushButton>
#include <QComboBox>
#include <memory>

class QVBoxLayout;
class QHBoxLayout;
class ProjectRefreshNotifier;

namespace Model {
class BoundaryCondition;
enum class BCType;
}

/**
 * @brief Panel for managing boundary condition definitions and node assignments
 * 
 * Features:
 * - Add/Edit/Delete BC definitions
 * - View BC table with Name, Type, Node columns
 * - Assign BCs to selected nodes
 * - Color customization for visualization
 */
class BCManagerPanel : public QWidget {
  Q_OBJECT

public:
  explicit BCManagerPanel(QWidget* parent = nullptr, ProjectRefreshNotifier* refreshNotifier = nullptr);
  ~BCManagerPanel() override = default;

  // Refresh display from ProjectManager data
  void refreshBCList() const;
  void updateBCUsage(const std::map<long, int>& nodeBCMap) const;
  void refreshFromProject();

  // Fill the quick-assign BC combo with the project's BCs, keeping the selection when it is still valid
  static void populateAssignCombo(QComboBox* combo);
signals:
  void bcSelectionChanged(int bcId);
  void assignBCRequested(int bcId);

private slots:
  void onAddBCClicked();
  void onEditBCClicked();
  void onDeleteBCClicked();
  void onAssignToNodesClicked();
  void onBCTableSelectionChanged();
  void onBCTableCellDoubleClicked(int row, int column);

private:
  void setupUI();
  void updateBCTable() const;
  int getSelectedBCId() const;
  void showBCDialog(int bcId = -1); // -1 for new BC

  // UI Components
  QTableWidget* bcTable_;
  QPushButton* addButton_;
  QPushButton* editButton_;
  QPushButton* deleteButton_;
  QPushButton* assignButton_;

  // Constants
  static constexpr int COL_NAME = 0;
  static constexpr int COL_COLOR = 1;
  static constexpr int COL_TYPE = 2;
  static constexpr int COL_NODES = 3;
};

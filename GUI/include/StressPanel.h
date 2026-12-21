#pragma once

#include <QWidget>

class QTableWidget;
class QPushButton;
class QLabel;
class ProjectRefreshNotifier;

/**
 * @brief Panel for managing stress scenarios
 * Each stress represents a complete pumping test setup
 */
class StressPanel : public QWidget {
  Q_OBJECT

public:
  explicit StressPanel(QWidget* parent = nullptr, ProjectRefreshNotifier* refreshNotifier = nullptr);
  // Rebuilds the table and summary from StressData (after File -> New or a load replaced its content).
  void refreshTable();
  void refreshFromProject();

private slots:
  void onAddStress();
  void onEditStress();
  void onDuplicateStress();
  void onRemoveStress();
  void onStressSelectionChanged();

private:
  void setupUI();
  void showStressEditDialog(int stressId);
  void ensureStressSelected();
  void updateInfoPanel(int stressId) const;

  QTableWidget* tblStresses_{nullptr};
  QPushButton* btnAdd_{nullptr};
  QPushButton* btnEdit_{nullptr};
  QPushButton* btnDuplicate_{nullptr};
  QPushButton* btnRemove_{nullptr};
  QLabel* stressSummary_{nullptr};
};

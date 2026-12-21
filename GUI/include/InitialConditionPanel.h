#pragma once

#include <QWidget>


class QGroupBox;
class QDoubleSpinBox;
class QPushButton;
class QLabel;
class ProjectRefreshNotifier;

/**
 * @brief Initial condition panel for Setting tab
 * Allows setting uniform initial conditions and opening table dialog for node-specific editing
 */
class InitialConditionPanel : public QWidget {
  Q_OBJECT

public:
  explicit InitialConditionPanel(QWidget* parent = nullptr, ProjectRefreshNotifier* refreshNotifier = nullptr);

  void loadInitialConditions();
  void refreshNodeCount(); // node count and Edit button only: pending inputs stay (grid edits, undo/redo)
  void refreshFromProject();

public slots:
  void onGridChanged(); //  NEW: Public slot to refresh when grid changes


private slots:
  void onUniformHeadChanged(double head) const;
  void onUniformConcentrationChanged(double conc) const;
  void onApplyUniform();
  void onEditTable();
  void onImport();
  void onExport();

private:
  void setupUI();

  // Single group box for all initial conditions
  QGroupBox* initialConditionGroup_{nullptr};
  QDoubleSpinBox* spnConstantHead_{nullptr};
  QDoubleSpinBox* spnUniformFlux_{nullptr};
  QDoubleSpinBox* spnConstantConc_{nullptr};
  QDoubleSpinBox* spnUniformSoluteFlux_{nullptr};
  QPushButton* btnApplyUniform_{nullptr};
  QLabel* lblNodeCount_{nullptr};
  QPushButton* btnEditHead_{nullptr};
  QPushButton* btnImport_{nullptr};
  QPushButton* btnExport_{nullptr};

  // Track if we're loading to prevent save loops
  bool isLoading_{false};
};

#pragma once

#include <QWidget>
#include <vector>

class QGroupBox;
class QDoubleSpinBox;
class QPushButton;
class QLabel;

/**
 * @brief Initial condition panel for Setting tab
 * Allows setting uniform initial conditions and opening table dialog for node-specific editing
 */
class InitialConditionPanel : public QWidget {
  Q_OBJECT

 public:
  explicit InitialConditionPanel(QWidget* parent = nullptr);

  void loadInitialConditions();
  void saveInitialConditions();

 signals:
  void signalInitialConditionsChanged();

 private slots:
  void onUniformValueChanged();
  void onApplyUniform();
  void onEditTable();
  void onImport();
  void onExport();

 private:
  void setupUI();

  // Single group box for all initial conditions
  QGroupBox* initialConditionGroup_{nullptr};
  QDoubleSpinBox* spnUniformHead_{nullptr};
  QDoubleSpinBox* spnUniformFlux_{nullptr};
  QDoubleSpinBox* spnUniformConcentration_{nullptr};
  QDoubleSpinBox* spnUniformSoluteFlux_{nullptr};
  QPushButton* btnApplyUniform_{nullptr};
  QLabel* lblNodeCount_{nullptr};
  QPushButton* btnEditTable_{nullptr};
  QPushButton* btnImport_{nullptr};
  QPushButton* btnExport_{nullptr};

  // Track if we're loading to prevent save loops
  bool isLoading_{false};
};
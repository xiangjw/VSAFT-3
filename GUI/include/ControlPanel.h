#pragma once

#include <QWidget>
#include <QStringList>

class QGroupBox;
class QComboBox;
class QSpinBox;
class QDoubleSpinBox;
class QCheckBox;
class QPushButton;
class QLabel;
class QListWidget;
class QDialogButtonBox;
class WellPanel;
class StressPanel;
class ProjectRefreshNotifier;

/**
 * @brief Control panel for Control tab
 * Contains: Wells, Stresses, Output Control, Inverse Control (SLE), Linear Solver
 * Based on old VSAFTGUI ControlPage design
 */
class ControlPanel : public QWidget {
  Q_OBJECT

public:
  explicit ControlPanel(QWidget* parent = nullptr, ProjectRefreshNotifier* refreshNotifier = nullptr);

  /// Called after a project is loaded to repopulate the wells table.
  void refreshWells() const;
  void refreshFromProject();
  void refreshInverseControl(); // also refreshes Output Control: both follow the model and simulation type

  /// Ask for a simulation directory, export the input files there and run the solver dialog.
  void runSimulation();

  /// Set the backend for the next in-process solver launch.
  void applySolverEnvironment() const;

signals:
  void statusMessage(const QString& message, int timeout);
  void simulationFinished(bool success);

private slots:
  // Output Control
  void onOutputOptionChanged();
  void onAddOutputTime();
  void onRemoveOutputTime();
  void onImportOutputTimes();

private:
  void setupUI();
  void refreshOutputControl();
  void saveInverseControl();

  QString simulationDirectory_; // Last used simulation directory

  // Wells and Stresses panels (always visible)
  WellPanel* wellPanel_{nullptr};
  StressPanel* stressPanel_{nullptr};
  ProjectRefreshNotifier* refreshNotifier_{nullptr};

  // ========== Output Control ==========
  QGroupBox* outputGroup_{nullptr};
  bool refreshingOutputControl_{false};
  QLabel* lblOutputOption_{nullptr};
  QComboBox* cmbOutputOption_{nullptr}; // Final Time Only | Every Interval | User Specified (TimeStepData::OutputMode)
  QLabel* lblTimeInterval_{nullptr};
  QDoubleSpinBox* spnTimeInterval_{nullptr};
  QLabel* lblOutputTimes_{nullptr};
  QListWidget* lstOutputTimes_{nullptr};
  QPushButton* btnAddTime_{nullptr};
  QPushButton* btnRemoveTime_{nullptr};
  QPushButton* btnImportTimes_{nullptr};

  // ========== SLE Control ==========
  QGroupBox* sleGroup_{nullptr};
  QSpinBox* spnMaxIterations_{nullptr};
  QDoubleSpinBox* spnConductivityStabilizer_{nullptr};
  QDoubleSpinBox* spnHeadStabilizer_{nullptr};
  QDoubleSpinBox* spnDynamicStabilizer_{nullptr};
  QDoubleSpinBox* spnVarianceTolerance_{nullptr};
  QDoubleSpinBox* spnHeadTolerance_{nullptr};
  QCheckBox* chkInvertConductivity_{nullptr};
  QCheckBox* chkInvertStorage_{nullptr};
  bool refreshingInverseControl_{false};
  QComboBox* cmbSolver_{nullptr};

  // Constants
  static const QStringList OutputOptions;
};

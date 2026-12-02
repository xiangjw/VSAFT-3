#pragma once

#include <QWidget>
#include <QStringList>

class QGroupBox;
class QComboBox;
class QSpinBox;
class QDoubleSpinBox;
class QCheckBox;
class QRadioButton;
class QPushButton;
class QLabel;
class QListWidget;
class QDialogButtonBox;
class WellPanel;
class StressPanel;

/**
 * @brief Control panel for Control tab
 * Contains: Wells, Stresses, Output Control, SLE Control, Advanced Options
 * Based on old VSAFTGUI ControlPage design
 */
class ControlPanel : public QWidget {
  Q_OBJECT

public:
  explicit ControlPanel(QWidget* parent = nullptr);

  /// Called after a project is loaded to repopulate the wells table.
  void refreshWells() const;

  /// Ask for a simulation directory, export the input files there and run the solver dialog.
  void runSimulation();

  /// Set the backend for the next in-process solver launch.
  void applySolverEnvironment() const;

signals:
  // ✅ ADD THIS: Forward stress change signal
  void signalCurrentStressChanged(int stressId);
  void statusMessage(const QString& message, int timeout);
  void simulationFinished(bool success);

private slots:
  // Output Control
  void onOutputOptionChanged() const;
  void onAddOutputTime();
  void onRemoveOutputTime() const;
  void onImportOutputTimes();

  // Advanced Options
  void onAdvancedToggled(bool checked) const;

private:
  void setupUI();
  static void loadSettings();
  static void saveSettings();

  QString simulationDirectory_; // Last used simulation directory

  // Wells and Stresses panels (always visible)
  WellPanel* wellPanel_{nullptr};
  StressPanel* stressPanel_{nullptr};

  // ========== Output Control ==========
  QGroupBox* outputGroup_{nullptr};
  QCheckBox* chkCreateLog_{nullptr};
  QLabel* lblOutputOption_{nullptr};
  QComboBox* cmbOutputOption_{nullptr}; // Every Time Step | At intervals | User Specified
  QLabel* lblTimeInterval_{nullptr};
  QDoubleSpinBox* spnTimeInterval_{nullptr};
  QLabel* lblOutputTimes_{nullptr};
  QListWidget* lstOutputTimes_{nullptr};
  QPushButton* btnAddTime_{nullptr};
  QPushButton* btnRemoveTime_{nullptr};
  QPushButton* btnImportTimes_{nullptr};
  QDialogButtonBox* timeButtonBox_{nullptr};

  // ========== SLE Control ==========
  QGroupBox* sleGroup_{nullptr};
  QRadioButton* rdoSimultaneous_{nullptr};
  QRadioButton* rdoSequential_{nullptr};
  QSpinBox* spnMaxIterations_{nullptr};
  QSpinBox* spnMaxLoops_{nullptr};
  QDoubleSpinBox* spnConductivityStabilizer_{nullptr};
  QDoubleSpinBox* spnHeadStabilizer_{nullptr};
  QDoubleSpinBox* spnDynamicStabilizer_{nullptr};
  QDoubleSpinBox* spnVarianceTolerance_{nullptr};
  QDoubleSpinBox* spnHeadTolerance_{nullptr};
  QComboBox* cmbSolver_{nullptr};

  // ========== Advanced Options ==========
  QPushButton* btnAdvanced_{nullptr};
  QGroupBox* advancedGroup_{nullptr};
  QCheckBox* chkPerturbations_{nullptr};
  QCheckBox* chkSensitivity_{nullptr};
  QCheckBox* chkCovariance_{nullptr};
  QCheckBox* chkCokriging_{nullptr};
  QCheckBox* chkPrintout_{nullptr};

  // Advanced Output
  QGroupBox* advancedOutputGroup_{nullptr};
  QCheckBox* chkHeadCovariance_{nullptr};
  QCheckBox* chkWaterContentCovariance_{nullptr};
  QCheckBox* chkUnsaturatedCovariance_{nullptr};

  // Constants
  static const QStringList OutputOptions;
};

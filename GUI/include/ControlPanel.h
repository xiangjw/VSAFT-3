#pragma once

#include <QWidget>
#include <QStringList>
#include "SolverExecution.h"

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
  void refreshInverseControl(); // also refreshes Output Control: both follow the model and simulation type

  /// Ask for a run folder, export the input files there and run the solver dialog. Confirms first when
  /// the folder already holds a previous run.
  void runSimulation();

  /// The saved project file, so the run folder dialog opens beside it. A different project forgets the last folder.
  void setProjectFile(const QString& projectFile);

  /// Where the run folder dialog opens: the last run folder, else the project's folder, else Documents.
  static QString suggestedRunFolder(const QString& lastUsed, const QString& projectFile);

  /// Files in `folder` that a run overwrites (input control file and solver results), sorted.
  static QStringList filesARunReplaces(const QString& folder);

  /// The solver backend selected in the combo box.
  SolverBackend solverBackend() const;

signals:
  void statusMessage(const QString& message, int timeout);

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

  QString simulationDirectory_; // Last used run folder
  QString projectFile_;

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

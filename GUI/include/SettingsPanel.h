#pragma once

#include <QSet>
#include <QWidget>
#include <functional>
#include <vector>

class QLabel;
class QGroupBox;
class QLineEdit;
class QComboBox;
class QRadioButton;
class QCheckBox;
class QSpinBox;
class QDoubleSpinBox;
namespace Model { class ModelSettings; }
class ProjectRefreshNotifier;

/// One Settings widget wired to one ModelSettings value.
struct SettingsField {
  std::function<void(const Model::ModelSettings&)> load;
  std::function<void(Model::ModelSettings&)> save;
};

/**
 * @brief Settings panel for General tab
 * Contains all simulation settings organized by category
 * Settings are auto-saved on change and validated on project save
 */
class SettingsPanel : public QWidget {
  Q_OBJECT

public:
  explicit SettingsPanel(QWidget* parent = nullptr, ProjectRefreshNotifier* refreshNotifier = nullptr);

  void loadSettings();
  void refreshFromProject();

signals:
  void signalSettingsChanged();

private slots:
  void onSimulationTypeChanged(int index);

private:
  void setupUI();
  void saveSettings();
  /// Commits the time steps the user has typed (and only those) through ProjectManager; shows why if refused.
  void saveTimeSteps();
  void buildFields();
  void updateTransientControls() const;
  void updateTransportControls() const;

  // UI Components
  QGroupBox* problemGroup_;
  QLineEdit* txtTitle_;
  QComboBox* cmbSimulationType_;
  QRadioButton* rbForward_; // ✅ Radio button
  QRadioButton* rbInverse_; // ✅ Radio button

  QGroupBox* controlGroup_;
  QRadioButton* rbPicard_;
  QRadioButton* rbNewtonRaphson_;
  QComboBox* cmbStorageScheme_;
  QRadioButton* rbConstant_;
  QRadioButton* rbLinear_;
  QSpinBox* spnMaxIterations_;
  QDoubleSpinBox* spnHeadTolerance_;

  QGroupBox* timeGroup_;
  QDoubleSpinBox* spnTimeInitial_;
  QDoubleSpinBox* spnTimeMaximum_;
  QDoubleSpinBox* spnTimeMultiplier_;
  QDoubleSpinBox* spnTimeTotal_;
  QSpinBox* spnTimeReduction_;
  QLabel* lblTimeStepMessage_;
  QLabel* lblSettingsMessage_;
  QSet<const QWidget*> editedTimeSteps_; // spinboxes the user changed since the last load; the rest keep stored values

  QGroupBox* headTypeGroup_;
  QRadioButton* rbPressure_;
  QRadioButton* rbTotal_;

  QGroupBox* transportGroup_;
  QCheckBox* chkTracePulse_;
  QDoubleSpinBox* spnPartitioning_;
  QDoubleSpinBox* spnForwardRate_;
  QDoubleSpinBox* spnBackwardRate_;
  QDoubleSpinBox* spnEquilibrium_;
  QDoubleSpinBox* spnDecay_;

  std::vector<SettingsField> fields_; // every field except the time steps
  bool isLoading_{false};  // Loading flag
};

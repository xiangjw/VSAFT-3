#pragma once

#include <QWidget>

class QComboBox;
class QLineEdit;
class QSpinBox;
class QDoubleSpinBox;
class QPushButton;
class QCheckBox;
class QGroupBox;

/**
 * @brief Simulation settings panel for General tab
 * Contains solver settings, time stepping, and output options
 */
class SettingsPanel : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPanel(QWidget* parent = nullptr);
    ~SettingsPanel() override = default;

signals:
    void signalSettingsChanged();

private slots:
    void onSimulationTypeChanged(int index);
    void onBrowseOutputDirectory();
    void onApplySettings();

private:
    void setupUI();
    void loadSettings();
    void saveSettings();
    void updateTransientControls();

    // Simulation Type
    QGroupBox* simulationGroup_{nullptr};
    QComboBox* cmbSimulationType_{nullptr};
    
    // Solver Settings
    QGroupBox* solverGroup_{nullptr};
    QDoubleSpinBox* spnConvergence_{nullptr};
    QSpinBox* spnMaxIterations_{nullptr};
    QDoubleSpinBox* spnRelaxation_{nullptr};
    
    // Time Stepping (for transient)
    QGroupBox* timeGroup_{nullptr};
    QDoubleSpinBox* spnTimeStep_{nullptr};
    QDoubleSpinBox* spnTotalTime_{nullptr};
    QSpinBox* spnOutputInterval_{nullptr};
    
    // Output Settings
    QGroupBox* outputGroup_{nullptr};
    QLineEdit* txtOutputDir_{nullptr};
    QPushButton* btnBrowse_{nullptr};
    QCheckBox* chkSaveVTK_{nullptr};
    QCheckBox* chkSaveTecplot_{nullptr};
    
    QPushButton* btnApply_{nullptr};
};
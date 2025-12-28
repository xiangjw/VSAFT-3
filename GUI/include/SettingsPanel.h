#pragma once

#include <QWidget>

class QComboBox;
class QSpinBox;
class QDoubleSpinBox;
class QLineEdit;
class QCheckBox;
class QRadioButton;
class QPushButton;
class QGroupBox;

/**
 * @brief Settings panel for General tab
 * Contains all simulation settings organized by category
 * Settings are auto-saved on change and validated on project save
 */
class SettingsPanel : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPanel(QWidget* parent = nullptr);
    ~SettingsPanel() override = default;

    // Public method to validate settings (called before project save)
    bool validateSettings(QString& errorMessage);

private slots:
    void onSimulationTypeChanged(int index);

private:
    void setupUI();
    void loadSettings();
    void saveSettings();
    void connectAutoSave();
    void blockAllSignals(bool block);
    void updateTransientControls();
    void updateTransportControls();

    // Problem definition
    QGroupBox* problemGroup_{nullptr};
    QLineEdit* txtTitle_{nullptr};
    QComboBox* cmbSimulationType_{nullptr};
    QRadioButton* rbForward_{nullptr};
    QRadioButton* rbInverse_{nullptr};
    
    // Simulation control
    QGroupBox* controlGroup_{nullptr};
    QRadioButton* rbPicard_{nullptr};
    QRadioButton* rbNewtonRaphson_{nullptr};
    QComboBox* cmbStorageScheme_{nullptr};
    QRadioButton* rbConstant_{nullptr};
    QRadioButton* rbLinear_{nullptr};
    QSpinBox* spnMaxIterations_{nullptr};
    QDoubleSpinBox* spnHeadTolerance_{nullptr};
    
    // Head Type (moved above time steps)
    QGroupBox* headTypeGroup_{nullptr};
    QRadioButton* rbPressure_{nullptr};
    QRadioButton* rbTotal_{nullptr};
    
    // Time stepping
    QGroupBox* timeGroup_{nullptr};
    QDoubleSpinBox* spnTimeInitial_{nullptr};
    QDoubleSpinBox* spnTimeMaximum_{nullptr};
    QDoubleSpinBox* spnTimeMultiplier_{nullptr};
    QDoubleSpinBox* spnTimeTotal_{nullptr};
    QSpinBox* spnTimeReduction_{nullptr};
    
    // Solute transport properties (without head type)
    QGroupBox* transportGroup_{nullptr};
    QCheckBox* chkTracePulse_{nullptr};
    QDoubleSpinBox* spnPartitioning_{nullptr};
    QDoubleSpinBox* spnForwardRate_{nullptr};
    QDoubleSpinBox* spnBackwardRate_{nullptr};
    QDoubleSpinBox* spnEquilibrium_{nullptr};
    QDoubleSpinBox* spnDecay_{nullptr};
};

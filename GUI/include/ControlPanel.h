#pragma once

#include <QWidget>

class QGroupBox;
class QComboBox;
class QSpinBox;
class QCheckBox;
class QPushButton;
class WellPanel;
class StressPanel;

/**
 * @brief Control panel for Control tab
 * Contains: Wells, Stresses, Output Control, SLE Control, Advanced Options
 */
class ControlPanel : public QWidget {
    Q_OBJECT

public:
    explicit ControlPanel(QWidget* parent = nullptr);
    ~ControlPanel() override = default;

private slots:
    void onAdvancedToggled(bool checked);
    void onOutputCheckChanged(int state);

private:
    void setupUI();
    void loadSettings();
    void saveSettings();
    void connectAutoSave();

    // ADD: Well and Stress panels
    WellPanel* wellPanel_{nullptr};
    StressPanel* stressPanel_{nullptr};

    // Output Control
    QGroupBox* outputGroup_{nullptr};
    QCheckBox* chkOutput_{nullptr};
    QComboBox* cmbOutputType_{nullptr};
    QSpinBox* spnOutputSteps_{nullptr};
    
    // SLE (Solver) Control
    QGroupBox* sleGroup_{nullptr};
    QComboBox* cmbSolver_{nullptr};
    QCheckBox* chkSLEMethod_{nullptr};
    
    // Inverse Control (for inverse problems)
    QGroupBox* inverseGroup_{nullptr};
    QSpinBox* spnConductivityStabilizer_{nullptr};
    QSpinBox* spnHeadStabilizer_{nullptr};
    QSpinBox* spnDynamicStabilizer_{nullptr};
    QSpinBox* spnVarianceTolerance_{nullptr};
    QSpinBox* spnHeadToleranceInverse_{nullptr};
    
    // Advanced Options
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
};
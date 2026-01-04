#pragma once

#include <QWidget>

class QGroupBox;
class QLineEdit;
class QComboBox;
class QRadioButton;
class QCheckBox;
class QSpinBox;
class QDoubleSpinBox;

/**
 * @brief Settings panel for General tab
 * Contains all simulation settings organized by category
 * Settings are auto-saved on change and validated on project save
 */
class SettingsPanel : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPanel(QWidget* parent = nullptr);
    
    void loadSettings();
    bool validateSettings(QString& errorMessage);

signals:
    void signalSettingsChanged();

private slots:
    void onSimulationTypeChanged(int index);
    
private:
    void setupUI();
    void saveSettings();
    void connectAutoSave();
    void blockAllSignals(bool block);
    void updateTransientControls();
    void updateTransportControls();
    
    // UI Components
    QGroupBox* problemGroup_;
    QLineEdit* txtTitle_;
    QComboBox* cmbSimulationType_;
    QRadioButton* rbForward_;      // ✅ Radio button
    QRadioButton* rbInverse_;      // ✅ Radio button
    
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
    
    bool isLoading_{false};  // ✅ ADDED: Loading flag
};

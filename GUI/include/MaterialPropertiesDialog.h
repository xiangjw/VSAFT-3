#pragma once

#include <QDialog>
#include "Types.h"

class QTabWidget;
class QLineEdit;
class QDoubleSpinBox;
class QCheckBox;
class QComboBox;
class QPushButton;
class QLabel;

class MaterialPropertiesDialog : public QDialog {
    Q_OBJECT

public:
    explicit MaterialPropertiesDialog(MaterialDef* material, QWidget* parent = nullptr);
    ~MaterialPropertiesDialog() override = default;

private slots:
    void onAccept();
    void onColorPick();
    void onHomogeneousChanged(int state);

private:
    void setupUI();
    void loadValues();
    void saveValues();

    MaterialDef* material_;
    MaterialDef backup_;  // For cancel operation

    // General tab
    QLineEdit* txtName_{nullptr};
    QPushButton* btnColor_{nullptr};
    QCheckBox* chkHomogeneous_{nullptr};
    
    // Hydraulic properties
    QDoubleSpinBox* spnKx_{nullptr};
    QDoubleSpinBox* spnKy_{nullptr};
    QDoubleSpinBox* spnKz_{nullptr};
    QDoubleSpinBox* spnSs_{nullptr};
    QDoubleSpinBox* spnPorosity_{nullptr};
    
    // Stochastic parameters (shown when not homogeneous)
    QWidget* stochasticWidget_{nullptr};
    QDoubleSpinBox* spnVariance_{nullptr};
    QComboBox* cmbCovarianceType_{nullptr};
    QDoubleSpinBox* spnCorrX_{nullptr};
    QDoubleSpinBox* spnCorrY_{nullptr};
    QDoubleSpinBox* spnCorrZ_{nullptr};
    
    QColor selectedColor_;
};
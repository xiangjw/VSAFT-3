#include "MaterialPropertiesDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QTabWidget>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QColorDialog>

MaterialPropertiesDialog::MaterialPropertiesDialog(MaterialDef* material, QWidget* parent)
    : QDialog(parent), material_(material), backup_(*material), selectedColor_(material->color) {
    
    setWindowTitle(QString("Material Properties - %1").arg(material->name));
    setMinimumWidth(500);
    setModal(true);
    
    setupUI();
    loadValues();
}

void MaterialPropertiesDialog::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    
    auto* tabWidget = new QTabWidget(this);
    
    // ========== General Tab ==========
    auto* generalTab = new QWidget();
    auto* generalLayout = new QFormLayout(generalTab);
    
    txtName_ = new QLineEdit(this);
    generalLayout->addRow("Name:", txtName_);
    
    auto* colorLayout = new QHBoxLayout();
    btnColor_ = new QPushButton("Pick Color", this);
    btnColor_->setMinimumHeight(30);
    colorLayout->addWidget(btnColor_);
    colorLayout->addStretch();
    generalLayout->addRow("Color:", colorLayout);
    
    chkHomogeneous_ = new QCheckBox("Homogeneous (deterministic)", this);
    chkHomogeneous_->setChecked(true);
    generalLayout->addRow("", chkHomogeneous_);
    
    tabWidget->addTab(generalTab, "General");
    
    // ========== Hydraulic Properties Tab ==========
    auto* hydraulicTab = new QWidget();
    auto* hydraulicLayout = new QFormLayout(hydraulicTab);
    
    spnKx_ = new QDoubleSpinBox(this);
    spnKx_->setRange(1e-10, 1e10);
    spnKx_->setDecimals(6);
    spnKx_->setValue(1.0);
    hydraulicLayout->addRow("Kx (m/day):", spnKx_);
    
    spnKy_ = new QDoubleSpinBox(this);
    spnKy_->setRange(1e-10, 1e10);
    spnKy_->setDecimals(6);
    spnKy_->setValue(1.0);
    hydraulicLayout->addRow("Ky (m/day):", spnKy_);
    
    spnKz_ = new QDoubleSpinBox(this);
    spnKz_->setRange(1e-10, 1e10);
    spnKz_->setDecimals(6);
    spnKz_->setValue(0.1);
    hydraulicLayout->addRow("Kz (m/day):", spnKz_);
    
    spnSs_ = new QDoubleSpinBox(this);
    spnSs_->setRange(1e-10, 1.0);
    spnSs_->setDecimals(8);
    spnSs_->setValue(0.0001);
    hydraulicLayout->addRow("Ss (1/m):", spnSs_);
    
    spnPorosity_ = new QDoubleSpinBox(this);
    spnPorosity_->setRange(0.001, 0.99);
    spnPorosity_->setDecimals(3);
    spnPorosity_->setValue(0.3);
    hydraulicLayout->addRow("Porosity:", spnPorosity_);
    
    tabWidget->addTab(hydraulicTab, "Hydraulic");
    
    // ========== Stochastic Parameters Tab ==========
    stochasticWidget_ = new QWidget();
    auto* stochasticLayout = new QFormLayout(stochasticWidget_);
    
    spnVariance_ = new QDoubleSpinBox(this);
    spnVariance_->setRange(0.0, 100.0);
    spnVariance_->setDecimals(4);
    spnVariance_->setValue(0.1);
    stochasticLayout->addRow("Variance:", spnVariance_);
    
    cmbCovarianceType_ = new QComboBox(this);
    cmbCovarianceType_->addItem("Exponential");
    cmbCovarianceType_->addItem("Gaussian");
    cmbCovarianceType_->addItem("Spherical");
    stochasticLayout->addRow("Covariance Type:", cmbCovarianceType_);
    
    spnCorrX_ = new QDoubleSpinBox(this);
    spnCorrX_->setRange(0.001, 10000.0);
    spnCorrX_->setDecimals(2);
    spnCorrX_->setValue(10.0);
    stochasticLayout->addRow("Correlation X (m):", spnCorrX_);
    
    spnCorrY_ = new QDoubleSpinBox(this);
    spnCorrY_->setRange(0.001, 10000.0);
    spnCorrY_->setDecimals(2);
    spnCorrY_->setValue(10.0);
    stochasticLayout->addRow("Correlation Y (m):", spnCorrY_);
    
    spnCorrZ_ = new QDoubleSpinBox(this);
    spnCorrZ_->setRange(0.001, 10000.0);
    spnCorrZ_->setDecimals(2);
    spnCorrZ_->setValue(1.0);
    stochasticLayout->addRow("Correlation Z (m):", spnCorrZ_);
    
    tabWidget->addTab(stochasticWidget_, "Stochastic");
    
    mainLayout->addWidget(tabWidget);
    
    // Dialog buttons
    auto* buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mainLayout->addWidget(buttonBox);
    
    // Connect signals
    connect(btnColor_, &QPushButton::clicked, this, &MaterialPropertiesDialog::onColorPick);
    connect(chkHomogeneous_, &QCheckBox::stateChanged, 
            this, &MaterialPropertiesDialog::onHomogeneousChanged);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &MaterialPropertiesDialog::onAccept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void MaterialPropertiesDialog::loadValues() {
    txtName_->setText(material_->name);
    selectedColor_ = material_->color;
    
    // Update color button appearance
    btnColor_->setStyleSheet(QString("QPushButton { background-color: %1; }")
                            .arg(selectedColor_.name()));
    
    spnKx_->setValue(material_->Kx);
    spnKy_->setValue(material_->Ky);
    spnKz_->setValue(material_->Kz);
    spnSs_->setValue(material_->Ss);
    spnPorosity_->setValue(0.3);  // Default, add to MaterialDef if needed
    
    // For now, assume homogeneous
    chkHomogeneous_->setChecked(true);
    stochasticWidget_->setEnabled(false);
}

void MaterialPropertiesDialog::saveValues() {
    material_->name = txtName_->text();
    material_->color = selectedColor_;
    material_->Kx = spnKx_->value();
    material_->Ky = spnKy_->value();
    material_->Kz = spnKz_->value();
    material_->Ss = spnSs_->value();
}

void MaterialPropertiesDialog::onAccept() {
    saveValues();
    accept();
}

void MaterialPropertiesDialog::onColorPick() {
    QColor color = QColorDialog::getColor(selectedColor_, this, "Select Material Color");
    if (color.isValid()) {
        selectedColor_ = color;
        btnColor_->setStyleSheet(QString("QPushButton { background-color: %1; }")
                                .arg(selectedColor_.name()));
    }
}

void MaterialPropertiesDialog::onHomogeneousChanged(int state) {
    bool isStochastic = (state == Qt::Unchecked);
    stochasticWidget_->setEnabled(isStochastic);
}
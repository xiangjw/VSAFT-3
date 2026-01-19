#include "PropertyLegendDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include <QTimer>

PropertyLegendDialog::PropertyLegendDialog(QWidget* parent)
    : QDialog(parent) {
  setWindowTitle("Property Legend Settings");
  setMinimumWidth(450);

  auto* mainLayout = new QVBoxLayout(this);

  // Property info
  auto* infoGroup = new QGroupBox("Property Information", this);
  auto* infoLayout = new QVBoxLayout(infoGroup);
  
  lblPropertyName_ = new QLabel(this);
  lblPropertyName_->setStyleSheet("font-weight: bold; font-size: 12pt; color: #2a7fff;");
  infoLayout->addWidget(lblPropertyName_);

  lblDataRange_ = new QLabel(this);
  lblDataRange_->setStyleSheet("color: #666; font-size: 10pt;");
  infoLayout->addWidget(lblDataRange_);

  mainLayout->addWidget(infoGroup);

  // Settings
  auto* settingsGroup = new QGroupBox("Display Settings", this);
  auto* settingsLayout = new QFormLayout(settingsGroup);
  settingsLayout->setLabelAlignment(Qt::AlignRight);

  spinMin_ = new QDoubleSpinBox(this);
  spinMin_->setDecimals(6);
  spinMin_->setRange(-1e10, 1e10);
  spinMin_->setMinimumWidth(150);
  settingsLayout->addRow("Min Value:", spinMin_);

  spinMax_ = new QDoubleSpinBox(this);
  spinMax_->setDecimals(6);
  spinMax_->setRange(-1e10, 1e10);
  spinMax_->setMinimumWidth(150);
  settingsLayout->addRow("Max Value:", spinMax_);

  spinIntervals_ = new QSpinBox(this);
  spinIntervals_->setRange(2, 20);
  spinIntervals_->setValue(5);
  spinIntervals_->setToolTip("Number of color intervals in the legend");
  settingsLayout->addRow("Intervals:", spinIntervals_);

  chkLogScale_ = new QCheckBox("Use logarithmic scale", this);
  chkLogScale_->setToolTip("Apply log10 scaling (only for positive values)");
  settingsLayout->addRow("", chkLogScale_);

  mainLayout->addWidget(settingsGroup);

  // Buttons
  auto* btnLayout = new QHBoxLayout();
  
  btnAutoRange_ = new QPushButton("Auto Range", this);
  btnAutoRange_->setToolTip("Reset to actual data min/max");
  
  btnReset_ = new QPushButton("Reset", this);
  btnReset_->setToolTip("Reset to original values");
  
  btnApply_ = new QPushButton("Apply", this);
  btnApply_->setDefault(true);
  btnApply_->setStyleSheet("QPushButton { font-weight: bold; }");
  
  btnClose_ = new QPushButton("Close", this);

  btnLayout->addWidget(btnAutoRange_);
  btnLayout->addWidget(btnReset_);
  btnLayout->addStretch();
  btnLayout->addWidget(btnApply_);
  btnLayout->addWidget(btnClose_);

  mainLayout->addLayout(btnLayout);

  // Connections
  connect(btnAutoRange_, &QPushButton::clicked, this, &PropertyLegendDialog::onAutoRange);
  connect(btnReset_, &QPushButton::clicked, this, &PropertyLegendDialog::onReset);
  connect(btnApply_, &QPushButton::clicked, this, &PropertyLegendDialog::onApply);
  connect(btnClose_, &QPushButton::clicked, this, &QDialog::accept);
  
  // Apply on Enter in spinboxes
  connect(spinMin_, &QDoubleSpinBox::editingFinished, this, &PropertyLegendDialog::onApply);
  connect(spinMax_, &QDoubleSpinBox::editingFinished, this, &PropertyLegendDialog::onApply);
}

void PropertyLegendDialog::setPropertyInfo(const QString& propertyName,
                                           Model::HydroProperty property,
                                           double minValue,
                                           double maxValue) {
  propertyName_ = propertyName;
  property_ = property;
  dataMin_ = minValue;
  dataMax_ = maxValue;
  originalMin_ = minValue;
  originalMax_ = maxValue;

  lblPropertyName_->setText(propertyName);
  
  QString rangeText;
  if (std::abs(dataMin_) < 0.001 || std::abs(dataMin_) > 1000.0 ||
      std::abs(dataMax_) < 0.001 || std::abs(dataMax_) > 1000.0) {
    rangeText = QString("Data Range: %1 to %2")
                .arg(dataMin_, 0, 'e', 2)
                .arg(dataMax_, 0, 'e', 2);
  } else {
    rangeText = QString("Data Range: %1 to %2")
                .arg(dataMin_, 0, 'f', 3)
                .arg(dataMax_, 0, 'f', 3);
  }
  lblDataRange_->setText(rangeText);

  spinMin_->setValue(minValue);
  spinMax_->setValue(maxValue);

  // Auto-detect if log scale makes sense (span > 2 orders of magnitude)
  bool suggestLog = dataMin_ > 0 && (dataMax_ / dataMin_) > 100.0;
  chkLogScale_->setChecked(suggestLog);
  chkLogScale_->setEnabled(dataMin_ > 0);
}

double PropertyLegendDialog::getMinValue() const {
  return spinMin_->value();
}

double PropertyLegendDialog::getMaxValue() const {
  return spinMax_->value();
}

int PropertyLegendDialog::getIntervals() const {
  return spinIntervals_->value();
}

bool PropertyLegendDialog::isLogScale() const {
  return chkLogScale_->isChecked();
}

void PropertyLegendDialog::onApply() {
  double minVal = getMinValue();
  double maxVal = getMaxValue();
  
  // Validate range
  if (minVal >= maxVal) {
    lblDataRange_->setText("<font color='red'>Error: Min must be less than Max!</font>");
    return;
  }
  
  if (isLogScale() && minVal <= 0) {
    lblDataRange_->setText("<font color='red'>Error: Log scale requires positive values!</font>");
    chkLogScale_->setChecked(false);
    return;
  }
  
  emit settingsApplied(minVal, maxVal, getIntervals(), isLogScale());
  
  // Update status
  lblDataRange_->setStyleSheet("color: #060; font-size: 10pt;");
  lblDataRange_->setText("✓ Settings applied");
  
  QTimer::singleShot(2000, this, [this]() {
    lblDataRange_->setStyleSheet("color: #666; font-size: 10pt;");
    QString rangeText = QString("Data Range: %1 to %2")
                        .arg(dataMin_, 0, 'g', 4)
                        .arg(dataMax_, 0, 'g', 4);
    lblDataRange_->setText(rangeText);
  });
}

void PropertyLegendDialog::onReset() {
  spinMin_->setValue(originalMin_);
  spinMax_->setValue(originalMax_);
  spinIntervals_->setValue(5);
  chkLogScale_->setChecked(dataMin_ > 0 && (dataMax_ / dataMin_) > 100.0);
}

void PropertyLegendDialog::onAutoRange() {
  spinMin_->setValue(dataMin_);
  spinMax_->setValue(dataMax_);
}
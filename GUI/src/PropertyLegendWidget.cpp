#include "PropertyLegendWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <cmath>

PropertyLegendWidget::PropertyLegendWidget(QWidget* parent)
  : QWidget(parent) {
  setupUI();
}

void PropertyLegendWidget::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(5, 5, 5, 5);
  mainLayout->setSpacing(3);

  // Title
  auto* titleLabel = new QLabel("<b>Property Legend</b>", this);
  mainLayout->addWidget(titleLabel);

  // Property name
  lblPropertyName_ = new QLabel("Property: None", this);
  lblPropertyName_->setStyleSheet("QLabel { font-weight: bold; color: #2a7fff; }");
  mainLayout->addWidget(lblPropertyName_);

  // Range display
  auto* rangeLayout = new QHBoxLayout();
  rangeLayout->addWidget(new QLabel("Min:", this));
  lblMinValue_ = new QLabel("0.0", this);
  lblMinValue_->setStyleSheet("QLabel { color: #0000ff; }"); // Blue
  rangeLayout->addWidget(lblMinValue_);
  rangeLayout->addStretch();
  rangeLayout->addWidget(new QLabel("Max:", this));
  lblMaxValue_ = new QLabel("1.0", this);
  lblMaxValue_->setStyleSheet("QLabel { color: #ff0000; }"); // Red
  rangeLayout->addWidget(lblMaxValue_);
  mainLayout->addLayout(rangeLayout);

  // Edit button
  btnEdit_ = new QPushButton("Edit Range...", this);
  btnEdit_->setToolTip("Click to customize min/max values, intervals, and scale");
  connect(btnEdit_, &QPushButton::clicked, this, &PropertyLegendWidget::onEditSettings);
  mainLayout->addWidget(btnEdit_);

  mainLayout->addStretch();
}

void PropertyLegendWidget::setPropertyName(const QString& name) {
  propertyName_ = name;
  lblPropertyName_->setText(QString("Property: %1").arg(name));
}

void PropertyLegendWidget::setRange(double minValue, double maxValue) {
  minValue_ = minValue;
  maxValue_ = maxValue;
  updateDisplay();
}

void PropertyLegendWidget::setIntervals(int intervals) {
  intervals_ = intervals;
}

void PropertyLegendWidget::setLogScale(bool enabled) {
  logScale_ = enabled;
  updateDisplay();
}

void PropertyLegendWidget::updateDisplay() {
  // Format based on magnitude
  auto formatValue = [](double value) -> QString {
    if (std::abs(value) < 0.001 || std::abs(value) > 1000.0) {
      return QString::number(value, 'e', 2);
    } else {
      return QString::number(value, 'f', 3);
    }
  };

  lblMinValue_->setText(formatValue(minValue_));
  lblMaxValue_->setText(formatValue(maxValue_));

  if (logScale_) {
    lblPropertyName_->setText(QString("Property: %1 (Log Scale)").arg(propertyName_));
  } else {
    lblPropertyName_->setText(QString("Property: %1").arg(propertyName_));
  }
}

void PropertyLegendWidget::onEditSettings() {
  // Create settings dialog
  QDialog dialog(this);
  dialog.setWindowTitle("Property Legend Settings");
  dialog.resize(350, 250);

  auto* layout = new QFormLayout(&dialog);

  // Min value
  spnMinValue_ = new QDoubleSpinBox(&dialog);
  spnMinValue_->setRange(-1e10, 1e10);
  spnMinValue_->setDecimals(6);
  spnMinValue_->setValue(minValue_);
  layout->addRow("Minimum Value:", spnMinValue_);

  // Max value
  spnMaxValue_ = new QDoubleSpinBox(&dialog);
  spnMaxValue_->setRange(-1e10, 1e10);
  spnMaxValue_->setDecimals(6);
  spnMaxValue_->setValue(maxValue_);
  layout->addRow("Maximum Value:", spnMaxValue_);

  // Intervals
  spnIntervals_ = new QSpinBox(&dialog);
  spnIntervals_->setRange(2, 20);
  spnIntervals_->setValue(intervals_);
  layout->addRow("Number of Intervals:", spnIntervals_);

  // Log scale
  chkLogScale_ = new QCheckBox("Use logarithmic scale", &dialog);
  chkLogScale_->setChecked(logScale_);
  chkLogScale_->setToolTip("Useful for properties with large range (e.g., permeability)");
  layout->addRow(chkLogScale_);

  // Buttons
  auto* buttonBox = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::RestoreDefaults,
      &dialog);

  connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  connect(buttonBox->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked,
          this, &PropertyLegendWidget::onResetToAuto);

  layout->addRow(buttonBox);

  // Show dialog
  if (dialog.exec() == QDialog::Accepted) {
    onApplySettings();
  }
}

void PropertyLegendWidget::onApplySettings() {
  if (!spnMinValue_ || !spnMaxValue_ || !spnIntervals_ || !chkLogScale_) {
    return;
  }

  minValue_ = spnMinValue_->value();
  maxValue_ = spnMaxValue_->value();
  intervals_ = spnIntervals_->value();
  logScale_ = chkLogScale_->isChecked();
  autoRange_ = false;

  updateDisplay();

  emit settingsChanged(minValue_, maxValue_, intervals_, logScale_);
}

void PropertyLegendWidget::onResetToAuto() {
  autoRange_ = true;
  
  // Signal to recalculate from data
  emit settingsChanged(-1.0, -1.0, intervals_, logScale_); // -1 means auto-calculate
}

double PropertyLegendWidget::minValue() const {
  return minValue_;
}

double PropertyLegendWidget::maxValue() const {
  return maxValue_;
}

int PropertyLegendWidget::intervals() const {
  return intervals_;
}

bool PropertyLegendWidget::isLogScale() const {
  return logScale_;
}
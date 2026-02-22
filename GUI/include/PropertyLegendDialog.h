#pragma once

#include <QDialog>
#include "HydroProperties.h"

class QDoubleSpinBox;
class QSpinBox;
class QCheckBox;
class QLabel;
class QPushButton;

class PropertyLegendDialog : public QDialog {
  Q_OBJECT

public:
  explicit PropertyLegendDialog(QWidget* parent = nullptr);

  void setPropertyInfo(const QString& propertyName,
                       Model::HydroProperty property,
                       double minValue,
                       double maxValue);

  double getMinValue() const;
  double getMaxValue() const;
  int getIntervals() const;
  bool isLogScale() const;

signals:
  void settingsApplied(double minVal, double maxVal, int intervals, bool logScale);

private slots:
  void onApply();
  void onReset() const;
  void onAutoRange() const;

private:
  QString propertyName_;
  Model::HydroProperty property_;
  double originalMin_{0.0};
  double originalMax_{1.0};
  double dataMin_{0.0};
  double dataMax_{1.0};

  QLabel* lblPropertyName_;
  QLabel* lblDataRange_;
  QDoubleSpinBox* spinMin_;
  QDoubleSpinBox* spinMax_;
  QSpinBox* spinIntervals_;
  QCheckBox* chkLogScale_;
  QPushButton* btnAutoRange_;
  QPushButton* btnReset_;
  QPushButton* btnApply_;
  QPushButton* btnClose_;
};
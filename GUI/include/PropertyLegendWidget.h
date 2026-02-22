#pragma once

#include <QWidget>
#include <QString>

class QLabel;
class QPushButton;
class QDoubleSpinBox;
class QSpinBox;
class QCheckBox;

/**
 * @brief Interactive legend for property visualization
 * Allows user to adjust min/max values, intervals, and log scale
 */
class PropertyLegendWidget : public QWidget {
  Q_OBJECT

public:
  explicit PropertyLegendWidget(QWidget* parent = nullptr);
  ~PropertyLegendWidget() override = default;

  void setPropertyName(const QString& name);
  void setRange(double minValue, double maxValue);
  void setIntervals(int intervals);
  void setLogScale(bool enabled);

  double minValue() const;
  double maxValue() const;
  int intervals() const;
  bool isLogScale() const;

signals:
  void settingsChanged(double minValue, double maxValue, int intervals, bool logScale);

private slots:
  void onEditSettings();
  void onApplySettings();
  void onResetToAuto();

private:
  void setupUI();
  void updateDisplay() const;

  QLabel* lblPropertyName_{nullptr};
  QLabel* lblMinValue_{nullptr};
  QLabel* lblMaxValue_{nullptr};
  QPushButton* btnEdit_{nullptr};

  // Settings dialog widgets (created on-demand)
  QDoubleSpinBox* spnMinValue_{nullptr};
  QDoubleSpinBox* spnMaxValue_{nullptr};
  QSpinBox* spnIntervals_{nullptr};
  QCheckBox* chkLogScale_{nullptr};

  QString propertyName_;
  double minValue_{0.0};
  double maxValue_{1.0};
  int intervals_{5};
  bool logScale_{false};
  bool autoRange_{true};
};
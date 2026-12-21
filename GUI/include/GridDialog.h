#pragma once

#include <QDialog>

// Forward declarations
class QTabWidget;
class QSpinBox;
class QDoubleSpinBox;
class QPushButton;
class QRadioButton;
class QGroupBox;
class QLabel;

/**
 * @brief Grid creation dialog for uniform grids
 * Similar to old GeometryDialog but with modern UI
 */
class GridDialog : public QDialog {
  Q_OBJECT

public:
  explicit GridDialog(QWidget* parent = nullptr);
  ~GridDialog() override = default;

  // Uniform grid
  int getNX() const;
  int getNY() const;
  int getNZ() const;
  double getDX() const;
  double getDY() const;
  double getDZ() const;

  // Origin
  double getOriginX() const;
  double getOriginY() const;
  double getOriginZ() const;

private slots:
  void onValidateAndAccept();

private:
  void setupUI();
  void createUniformTab();
  bool validateInput();

  QTabWidget* tabWidget_{nullptr};

  // Uniform grid controls
  QSpinBox* spinNX_{nullptr};
  QSpinBox* spinNY_{nullptr};
  QSpinBox* spinNZ_{nullptr};
  QDoubleSpinBox* spinDX_{nullptr};
  QDoubleSpinBox* spinDY_{nullptr};
  QDoubleSpinBox* spinDZ_{nullptr};

  // Origin controls
  QDoubleSpinBox* spinOriginX_{nullptr};
  QDoubleSpinBox* spinOriginY_{nullptr};
  QDoubleSpinBox* spinOriginZ_{nullptr};

  // Common controls
  QPushButton* btnOK_{nullptr};
  QPushButton* btnCancel_{nullptr};
  QLabel* lblSummary_{nullptr};
};

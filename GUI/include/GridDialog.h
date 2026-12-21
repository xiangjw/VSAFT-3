#pragma once

#include <QDialog>

// Forward declarations
class QVBoxLayout;
class QSpinBox;
class QDoubleSpinBox;
class QPushButton;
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

private slots:
  void onValidateAndAccept();

private:
  void setupUI();
  void createUniformControls(QVBoxLayout* layout);
  bool validateInput();

  // Uniform grid controls
  QSpinBox* spinNX_{nullptr};
  QSpinBox* spinNY_{nullptr};
  QSpinBox* spinNZ_{nullptr};
  QDoubleSpinBox* spinDX_{nullptr};
  QDoubleSpinBox* spinDY_{nullptr};
  QDoubleSpinBox* spinDZ_{nullptr};

  // Common controls
  QPushButton* btnOK_{nullptr};
  QPushButton* btnCancel_{nullptr};
  QLabel* lblSummary_{nullptr};
};

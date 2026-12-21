#include "GridDialog.h"
#include "ProjectManager.h"
#include "GridInputLimits.h"
#include "ThemeLoader.h"
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QTabWidget>
#include <QMessageBox>
#include <QDialogButtonBox>

GridDialog::GridDialog(QWidget* parent) : QDialog(parent) {
  setupUI();
  setWindowTitle("Grid Configuration");
  setModal(true);
  resize(700, 600);
}

void GridDialog::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);

  tabWidget_ = new QTabWidget(this);
  createUniformTab();
  mainLayout->addWidget(tabWidget_);

  // Origin section
  auto* originGroup = new QGroupBox("Grid Origin", this);
  auto* originLayout = new QHBoxLayout(originGroup);

  originLayout->addWidget(new QLabel("X:", this));
  spinOriginX_ = new QDoubleSpinBox(this);
  spinOriginX_->setRange(-1e9, 1e9);
  spinOriginX_->setDecimals(3);
  spinOriginX_->setValue(0.0);
  originLayout->addWidget(spinOriginX_);

  originLayout->addWidget(new QLabel("Y:", this));
  spinOriginY_ = new QDoubleSpinBox(this);
  spinOriginY_->setRange(-1e9, 1e9);
  spinOriginY_->setDecimals(3);
  spinOriginY_->setValue(0.0);
  originLayout->addWidget(spinOriginY_);

  originLayout->addWidget(new QLabel("Z:", this));
  spinOriginZ_ = new QDoubleSpinBox(this);
  spinOriginZ_->setRange(-1e9, 1e9);
  spinOriginZ_->setDecimals(3);
  spinOriginZ_->setValue(0.0);
  originLayout->addWidget(spinOriginZ_);

  mainLayout->addWidget(originGroup);

  // Summary label
  lblSummary_ = new QLabel("Total cells: 0", this);
  Theme::setRole(lblSummary_, "summary");
  mainLayout->addWidget(lblSummary_);

  // Buttons
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  btnOK_ = buttons->button(QDialogButtonBox::Ok);
  btnCancel_ = buttons->button(QDialogButtonBox::Cancel);
  Theme::setRole(btnOK_, "primary");
  connect(buttons, &QDialogButtonBox::accepted, this, &GridDialog::onValidateAndAccept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  mainLayout->addWidget(buttons);
}

void GridDialog::createUniformTab() {
  auto* uniformWidget = new QWidget(this);
  auto* layout = new QVBoxLayout(uniformWidget);

  auto* infoLabel = new QLabel(
      "Create a uniform grid with constant cell spacing in each direction.", this);
  infoLabel->setWordWrap(true);
  layout->addWidget(infoLabel);

  // Grid dimensions
  auto* dimGroup = new QGroupBox("Grid Dimensions", this);
  auto* dimLayout = new QGridLayout(dimGroup);

  dimLayout->addWidget(new QLabel("Number of cells in X:", this), 0, 0);
  spinNX_ = new QSpinBox(this);
  GridInputLimits::configureCount(spinNX_, GridInputLimits::Axis::X);
  spinNX_->setValue(10);
  dimLayout->addWidget(spinNX_, 0, 1);

  dimLayout->addWidget(new QLabel("Number of cells in Y:", this), 1, 0);
  spinNY_ = new QSpinBox(this);
  GridInputLimits::configureCount(spinNY_, GridInputLimits::Axis::Y);
  spinNY_->setValue(10);
  dimLayout->addWidget(spinNY_, 1, 1);

  dimLayout->addWidget(new QLabel("Number of cells in Z:", this), 2, 0);
  spinNZ_ = new QSpinBox(this);
  GridInputLimits::configureCount(spinNZ_, GridInputLimits::Axis::Z);
  spinNZ_->setValue(5);
  dimLayout->addWidget(spinNZ_, 2, 1);

  layout->addWidget(dimGroup);

  // Cell sizes
  auto* sizeGroup = new QGroupBox("Cell Spacing", this);
  auto* sizeLayout = new QGridLayout(sizeGroup);

  sizeLayout->addWidget(new QLabel("Cell size in X (ΔX):", this), 0, 0);
  spinDX_ = new QDoubleSpinBox(this);
  GridInputLimits::configureSpacing(spinDX_);
  spinDX_->setValue(1.0);
  sizeLayout->addWidget(spinDX_, 0, 1);

  sizeLayout->addWidget(new QLabel("Cell size in Y (ΔY):", this), 1, 0);
  spinDY_ = new QDoubleSpinBox(this);
  GridInputLimits::configureSpacing(spinDY_);
  spinDY_->setValue(1.0);
  sizeLayout->addWidget(spinDY_, 1, 1);

  sizeLayout->addWidget(new QLabel("Cell size in Z (ΔZ):", this), 2, 0);
  spinDZ_ = new QDoubleSpinBox(this);
  GridInputLimits::configureSpacing(spinDZ_);
  spinDZ_->setValue(1.0);
  sizeLayout->addWidget(spinDZ_, 2, 1);

  layout->addWidget(sizeGroup);

  // Update summary when values change
  connect(spinNX_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this] {
    lblSummary_->setText(QString("Total cells: %1 | Domain: %2 × %3 × %4")
                         .arg(spinNX_->value() * spinNY_->value() * spinNZ_->value())
                         .arg(spinNX_->value() * spinDX_->value(), 0, 'f', 1)
                         .arg(spinNY_->value() * spinDY_->value(), 0, 'f', 1)
                         .arg(spinNZ_->value() * spinDZ_->value(), 0, 'f', 1));
  });
  connect(spinNY_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this] {
    lblSummary_->setText(QString("Total cells: %1 | Domain: %2 × %3 × %4")
                         .arg(spinNX_->value() * spinNY_->value() * spinNZ_->value())
                         .arg(spinNX_->value() * spinDX_->value(), 0, 'f', 1)
                         .arg(spinNY_->value() * spinDY_->value(), 0, 'f', 1)
                         .arg(spinNZ_->value() * spinDZ_->value(), 0, 'f', 1));
  });
  connect(spinNZ_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this] {
    lblSummary_->setText(QString("Total cells: %1 | Domain: %2 × %3 × %4")
                         .arg(spinNX_->value() * spinNY_->value() * spinNZ_->value())
                         .arg(spinNX_->value() * spinDX_->value(), 0, 'f', 1)
                         .arg(spinNY_->value() * spinDY_->value(), 0, 'f', 1)
                         .arg(spinNZ_->value() * spinDZ_->value(), 0, 'f', 1));
  });

  layout->addStretch();
  tabWidget_->addTab(uniformWidget, "Uniform Grid");
}

void GridDialog::onValidateAndAccept() {
  if (validateInput())
    accept();
}

bool GridDialog::validateInput() {
  if (spinNX_->value() * spinNY_->value() * spinNZ_->value() > Module::ProjectManager::maxGridCells()) {
    QMessageBox::warning(this, "Too Many Cells", QString::fromStdString(Module::ProjectManager::gridLimitMessage()));
    return false;
  }
  return true;
}

int GridDialog::getNX() const { return spinNX_->value(); }
int GridDialog::getNY() const { return spinNY_->value(); }
int GridDialog::getNZ() const { return spinNZ_->value(); }
double GridDialog::getDX() const { return spinDX_->value(); }
double GridDialog::getDY() const { return spinDY_->value(); }
double GridDialog::getDZ() const { return spinDZ_->value(); }
double GridDialog::getOriginX() const { return spinOriginX_->value(); }
double GridDialog::getOriginY() const { return spinOriginY_->value(); }
double GridDialog::getOriginZ() const { return spinOriginZ_->value(); }

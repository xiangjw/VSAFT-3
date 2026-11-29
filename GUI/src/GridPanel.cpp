#include "GridPanel.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include "ThemeLoader.h"
#include "GridDialog.h"
#include "ProjectManager.h"
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>

GridPanel::GridPanel(QWidget* parent) : QWidget(parent) {
  setupUI();
  updateGridInfo();
}

void GridPanel::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setSpacing(Theme::sidebarSectionSpacing); // same as the Settings and Control tabs
  mainLayout->setContentsMargins(0, 0, 0, 0);

  // ========== Grid Summary Section ==========
  summaryGroup_ = new QGroupBox("Grid Information", this);
  auto* summaryLayout = new QGridLayout(summaryGroup_);
  summaryLayout->setHorizontalSpacing(Theme::sidebarFieldSpacing);
  summaryLayout->setVerticalSpacing(Theme::sidebarRowSpacing);
  summaryLayout->setColumnMinimumWidth(0, Theme::sidebarLabelWidth);
  summaryLayout->setColumnStretch(1, 1);

  const auto addSummaryRow = [summaryLayout, this](int row, const QString& label) {
    summaryLayout->addWidget(new QLabel(label, this), row, 0);
    auto* value = new QLabel(this);
    value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    summaryLayout->addWidget(value, row, 1);
    return value;
  };
  lblGridDimensions_ = addSummaryRow(0, tr("Dimensions"));
  lblTotalCells_ = addSummaryRow(1, tr("Total cells"));
  lblDomainSize_ = addSummaryRow(2, tr("Domain size"));
  auto* summarySpacer = new QWidget(this); // a widget, so it hides with the rest when collapsed
  summarySpacer->setFixedHeight(Theme::sidebarSectionSpacing);
  summaryLayout->addWidget(summarySpacer, 3, 0, 1, 2);
  lblMinCellSize_ = addSummaryRow(4, tr("Min cell size"));
  lblMaxCellSize_ = addSummaryRow(5, tr("Max cell size"));

  mainLayout->addWidget(summaryGroup_);
  Theme::makeCollapsible(summaryGroup_, false); // reference info; expand on demand

  // ========== Quick Grid Creation Section ==========
  createGroup_ = new QGroupBox("Create Uniform Grid", this);
  auto* createLayout = new QVBoxLayout(createGroup_);

  // NX/NY/NZ + ΔX/ΔY/ΔZ — paired in a grid so each row holds only two inputs,
  // keeping the minimum width well within the 300 px left-panel constraint.
  auto* ndGrid = new QGridLayout();
  ndGrid->setHorizontalSpacing(Theme::sidebarFieldSpacing);
  ndGrid->setVerticalSpacing(Theme::sidebarRowSpacing);
  ndGrid->setColumnMinimumWidth(0, Theme::sidebarLabelWidth);
  ndGrid->setColumnMinimumWidth(2, 24);
  ndGrid->setColumnStretch(1, 1); // spinbox column A expands
  ndGrid->setColumnStretch(3, 1); // spinbox column B expands

  // Row 0: NX  |  ΔX
  ndGrid->addWidget(new QLabel("NX:", this), 0, 0);
  spinNX_ = new QSpinBox(this);
  spinNX_->setRange(1, 500);
  spinNX_->setValue(10);
  ndGrid->addWidget(spinNX_, 0, 1);

  ndGrid->addWidget(new QLabel("ΔX:", this), 0, 2);
  spinDX_ = new QDoubleSpinBox(this);
  spinDX_->setDecimals(3);
  spinDX_->setRange(0.001, 999.99);
  spinDX_->setValue(1.0);
  ndGrid->addWidget(spinDX_, 0, 3);

  // Row 1: NY  |  ΔY
  ndGrid->addWidget(new QLabel("NY:", this), 1, 0);
  spinNY_ = new QSpinBox(this);
  spinNY_->setRange(1, 500);
  spinNY_->setValue(10);
  ndGrid->addWidget(spinNY_, 1, 1);

  ndGrid->addWidget(new QLabel("ΔY:", this), 1, 2);
  spinDY_ = new QDoubleSpinBox(this);
  spinDY_->setDecimals(3);
  spinDY_->setRange(0.001, 999.99);
  spinDY_->setValue(1.0);
  ndGrid->addWidget(spinDY_, 1, 3);

  // Row 2: NZ  |  ΔZ
  ndGrid->addWidget(new QLabel("NZ:", this), 2, 0);
  spinNZ_ = new QSpinBox(this);
  spinNZ_->setRange(1, 200);
  spinNZ_->setValue(5);
  ndGrid->addWidget(spinNZ_, 2, 1);

  ndGrid->addWidget(new QLabel("ΔZ:", this), 2, 2);
  spinDZ_ = new QDoubleSpinBox(this);
  spinDZ_->setDecimals(3);
  spinDZ_->setRange(0.001, 999.99);
  spinDZ_->setValue(1.0);
  ndGrid->addWidget(spinDZ_, 2, 3);

  createLayout->addLayout(ndGrid);

  btnCreateGrid_ = new QPushButton("Create Grid", this);
  Theme::setRole(btnCreateGrid_, "action");
  connect(btnCreateGrid_, &QPushButton::clicked, this, &GridPanel::onCreateUniformGrid);
  createLayout->addWidget(btnCreateGrid_);

  mainLayout->addWidget(createGroup_);

  // ========== Cell Spacing Editor Section ==========
  spacingGroup_ = new QGroupBox("Edit Cell Spacing && Refinement", this);
  auto* spacingLayout = new QVBoxLayout(spacingGroup_);
  spacingLayout->setSpacing(Theme::sidebarRowSpacing + 2);

  auto* dirButtonLayout = new QHBoxLayout();
  dirButtonLayout->setSpacing(Theme::sidebarFieldSpacing);
  btnEditX_ = new QPushButton("Edit X", this);
  btnEditY_ = new QPushButton("Edit Y", this);
  btnEditZ_ = new QPushButton("Edit Z", this);

  connect(btnEditX_, &QPushButton::clicked, this, &GridPanel::onEditXSpacing);
  connect(btnEditY_, &QPushButton::clicked, this, &GridPanel::onEditYSpacing);
  connect(btnEditZ_, &QPushButton::clicked, this, &GridPanel::onEditZSpacing);

  dirButtonLayout->addWidget(btnEditX_, 1);
  dirButtonLayout->addWidget(btnEditY_, 1);
  dirButtonLayout->addWidget(btnEditZ_, 1);
  spacingLayout->addLayout(dirButtonLayout);

  // Spacing table - SUPER COMPACT
  spacingTable_ = new QTableWidget(0, 3, this);
  spacingTable_->setHorizontalHeaderLabels({"Layer", "Size", "Refine"});
  // The narrow Size column elides long values: keep the tooltip on the full text after an edit too.
  // setToolTip re-emits itemChanged, so only write when it differs.
  connect(spacingTable_, &QTableWidget::itemChanged, this, [](QTableWidgetItem* item) {
    if (item->column() == 1 && item->toolTip() != item->text()) {
      item->setToolTip(item->text());
    }
  });

  // Make header smaller
  spacingTable_->horizontalHeader()->setDefaultSectionSize(60);
  spacingTable_->horizontalHeader()->setMinimumSectionSize(40);
  spacingTable_->horizontalHeader()->setMaximumHeight(18);

  // Make vertical header invisible to save space
  spacingTable_->verticalHeader()->setVisible(false);

  // Set very compact row height
  spacingTable_->verticalHeader()->setDefaultSectionSize(16);

  // Set specific column widths
  spacingTable_->setColumnWidth(0, 45); // Layer column - narrower
  spacingTable_->setColumnWidth(1, 70); // Size column
  spacingTable_->setColumnWidth(2, 55); // Refinement column - narrower

  // Adjust size policy and height
  spacingTable_->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
  spacingTable_->setMaximumHeight(400); // Allow more rows to be visible
  spacingTable_->setVisible(false);

  // Remove grid lines to make it cleaner
  spacingTable_->setShowGrid(true);
  Theme::setRole(spacingTable_, "spacing");

  spacingLayout->addWidget(spacingTable_);

  // Apply button only (Reset button removed)
  btnApplySpacing_ = new QPushButton("Apply", this);
  btnApplySpacing_->setEnabled(false);
  connect(btnApplySpacing_, &QPushButton::clicked, this, &GridPanel::onApplySpacing);
  spacingLayout->addWidget(btnApplySpacing_);

  mainLayout->addWidget(spacingGroup_);
  Theme::makeCollapsible(spacingGroup_, false); // rarely used; expand on demand

}

void GridPanel::onCreateUniformGrid() {
  nx_ = spinNX_->value();
  ny_ = spinNY_->value();
  nz_ = spinNZ_->value();
  dx_ = spinDX_->value();
  dy_ = spinDY_->value();
  dz_ = spinDZ_->value();

  // Initialize uniform spacing
  xSpacing_.assign(nx_, dx_);
  ySpacing_.assign(ny_, dy_);
  zSpacing_.assign(nz_, dz_);

  emit signalCreateGrid(nx_, ny_, nz_, dx_, dy_, dz_);

}

void GridPanel::promptNewGrid() {
  GridDialog dialog(this);
  if (dialog.exec() == QDialog::Accepted && dialog.getGridType() == GridDialog::Uniform) {
    emit signalCreateGrid(dialog.getNX(), dialog.getNY(), dialog.getNZ(), dialog.getDX(), dialog.getDY(),
                          dialog.getDZ());
  }
}

void GridPanel::onEditXSpacing() {
  showSpacingEditor('X', "X-Direction Cell Spacing");
}

void GridPanel::onEditYSpacing() {
  showSpacingEditor('Y', "Y-Direction Cell Spacing");
}

void GridPanel::onEditZSpacing() {
  showSpacingEditor('Z', "Z-Direction Cell Spacing");
}

void GridPanel::showSpacingEditor(const char direction, const QString& title) {
  currentDirection_ = direction;
  spacingGroup_->setTitle(title);

  const auto& spacing = currentDirection_ == 'X' ? xSpacing_ : currentDirection_ == 'Y' ? ySpacing_ : zSpacing_;
  if (spacing.empty()) {
    QMessageBox::information(this, "No Grid",
                             "Please create a grid first before editing spacing.");
    return;
  }

  editorOpen_ = true;
  fillSpacingTable();
  spacingTable_->setVisible(true);
  btnApplySpacing_->setEnabled(true);
}

// Rows for the current direction from the cached spacing; Refine shows the layer's stored split (1 = none).
// Applying a shown level again changes nothing, and a split cannot be lowered here.
void GridPanel::fillSpacingTable() {
  const auto& spacing = currentDirection_ == 'X' ? xSpacing_ : currentDirection_ == 'Y' ? ySpacing_ : zSpacing_;
  const auto& grid = Module::ProjectManager::instance().gridData();
  const auto& splits = currentDirection_ == 'X' ? grid.xRefinement()
                     : currentDirection_ == 'Y' ? grid.yRefinement() : grid.zRefinement();
  const int count = static_cast<int>(spacing.size());
  spacingTable_->setRowCount(count);

  for (int i = 0; i < count; ++i) {
    // Set very compact row height
    spacingTable_->setRowHeight(i, 16);

    // Layer number
    auto* itemLayer = new QTableWidgetItem(QString::number(i + 1));
    itemLayer->setFlags(itemLayer->flags() & ~Qt::ItemIsEditable);
    itemLayer->setTextAlignment(Qt::AlignCenter);
    spacingTable_->setItem(i, 0, itemLayer);

    // Shortest round-trip text: an unedited row parses back to the exact model value, so Apply sees no change.
    auto* itemSize = new QTableWidgetItem(QString::number(spacing[i], 'g', QLocale::FloatingPointShortest));
    itemSize->setToolTip(itemSize->text()); // the narrow column elides long values
    itemSize->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    spacingTable_->setItem(i, 1, itemSize);

    const int level = i < static_cast<int>(splits.size()) ? std::max<int>(1, splits[i]) : 1;
    auto* itemRefine = new QTableWidgetItem(QString::number(level));
    itemRefine->setTextAlignment(Qt::AlignCenter);
    spacingTable_->setItem(i, 2, itemRefine);
  }
}

void GridPanel::onApplySpacing() try {
  std::vector<double> newSpacing;
  std::vector<int> refinementLevels;
  const auto& grid = Module::ProjectManager::instance().gridData();
  const auto& splits = currentDirection_ == 'X' ? grid.xRefinement()
                     : currentDirection_ == 'Y' ? grid.yRefinement() : grid.zRefinement();
  int rowCount = spacingTable_->rowCount();

  for (int i = 0; i < rowCount; ++i) {
    // Get size
    bool ok;
    double size = spacingTable_->item(i, 1)->text().toDouble(&ok);
    if (!ok || !std::isfinite(size) || size <= 0.0) {
      QMessageBox::warning(this, "Invalid Input",
                           QString("Invalid size value at layer %1").arg(i + 1));
      return;
    }
    newSpacing.push_back(size);

    // Refinement level = number of divisions (1 = none). Checked against the Module's limit here,
    // before anything is applied: the spacing and refine signals cannot report a rejection.
    constexpr int maxLevel = Module::ProjectManager::kMaxRefinementLevel;
    int refLevel = spacingTable_->item(i, 2)->text().toInt(&ok);
    // A level left as shown is not an edit (a loaded file may hold one above the limit): send 1 = leave the layer.
    const int stored = i < static_cast<int>(splits.size()) ? std::max<int>(1, splits[i]) : 1;
    const bool unchanged = ok && refLevel == stored;
    if (ok && refLevel == 1 && stored > 1) { // the model cannot remove a split: say so instead of silently keeping it
      QMessageBox::warning(this, "Invalid Input",
                           QString("Layer %1 is already refined (%2). A refinement cannot be removed here; "
                                   "keep %2, or enter a different level from 2 to %3.")
                           .arg(i + 1).arg(stored).arg(maxLevel));
      return;
    }
    if (!ok || refLevel < 1 || (refLevel > maxLevel && !unchanged)) {
      QMessageBox::warning(this, "Invalid Input",
                           QString("Invalid refinement level at layer %1. Must be between 1 and %2.")
                           .arg(i + 1).arg(maxLevel));
      return;
    }
    refinementLevels.push_back(unchanged ? 1 : refLevel);
  }

  const bool anyRefinement = std::any_of(refinementLevels.begin(), refinementLevels.end(), [](const int level) { return level > 1; });
  // The refinement level IS the number of divisions (2 = split in two, ...). The panel owns the result message:
  // on refusal the rejected input stays in the table for correction.
  if (!Module::ProjectManager::instance().applyAxisEdit(
          currentDirection_, newSpacing,
          std::vector<unsigned char>(refinementLevels.begin(), refinementLevels.end()))) {
    QMessageBox::warning(this, "Grid Edit Failed", "Could not apply the grid edit. Layer sizes must give distinct coordinates.");
    return;
  }

  updateGridInfo();
  emit signalAxisEditApplied();

  if (anyRefinement) {
    QMessageBox::information(this, "Success",
                             QString("%1-direction spacing and refinement updated successfully.\n"
                                 "The grid has been rebuilt with the new structure.")
                             .arg(currentDirection_));
  } else {
    QMessageBox::information(this, "Success",
                             QString("%1-direction spacing updated successfully.").arg(currentDirection_));
  }
} catch (...) {
  QMessageBox::warning(this, "Grid Edit Failed", "Could not apply the grid edit.");
}

void GridPanel::updateGridInfo() {
  // The project owns the grid; a loaded project never went through onCreateUniformGrid.
  const auto& grid = Module::ProjectManager::instance().gridData();
  nx_ = grid.nx();
  ny_ = grid.ny();
  nz_ = grid.nz();
  xSpacing_ = grid.xSpacing();
  ySpacing_ = grid.ySpacing();
  zSpacing_ = grid.zSpacing();

  const bool hasGrid = !xSpacing_.empty() && !ySpacing_.empty() && !zSpacing_.empty();
  if (editorOpen_) {
    if (hasGrid) {
      fillSpacingTable(); // an open editor follows the project (undo, load, new), not its own cache
    } else { // File -> New: nothing to edit, and Apply on an empty table would do nothing useful
      editorOpen_ = false;
      spacingTable_->setRowCount(0);
      spacingTable_->setVisible(false);
      btnApplySpacing_->setEnabled(false);
    }
  }

  if (!hasGrid) {
    lblGridDimensions_->setText(tr("No grid"));
    lblTotalCells_->setText("0");
    lblDomainSize_->setText("—");
    lblMinCellSize_->setText("—");
    lblMaxCellSize_->setText("—");
    return;
  }

  // Calculate statistics on the refined grid (what is rendered and solved), not the base spacing
  const int totalCells = grid.totalRefinedCells();

  double domainX = 0.0, domainY = 0.0, domainZ = 0.0;
  for (double dx : xSpacing_)
    domainX += dx;
  for (double dy : ySpacing_)
    domainY += dy;
  for (double dz : zSpacing_)
    domainZ += dz;

  // A layer split into n parts has cells of size/n (0 counts as unrefined)
  double minCell = std::numeric_limits<double>::max(), maxCell = 0.0;
  const auto scan = [&](const std::vector<double>& spacing, const std::vector<unsigned char>& levels) {
    for (size_t i = 0; i < spacing.size(); ++i) {
      const double level = i < levels.size() && levels[i] > 1 ? levels[i] : 1;
      minCell = std::min(minCell, spacing[i] / level);
      maxCell = std::max(maxCell, spacing[i] / level);
    }
  };
  scan(xSpacing_, grid.xRefinement());
  scan(ySpacing_, grid.yRefinement());
  scan(zSpacing_, grid.zRefinement());

  // Update labels - No unit suffixes
  lblGridDimensions_->setText(QString("%1 × %2 × %3")
                              .arg(grid.refinedNx()).arg(grid.refinedNy()).arg(grid.refinedNz()));
  lblTotalCells_->setText(QString::number(totalCells));
  lblDomainSize_->setText(QString("%1 × %2 × %3")
                          .arg(domainX, 0, 'f', 2).arg(domainY, 0, 'f', 2).arg(domainZ, 0, 'f', 2));
  lblMinCellSize_->setText(QString::number(minCell, 'f', 2));
  lblMaxCellSize_->setText(QString::number(maxCell, 'f', 2));
}

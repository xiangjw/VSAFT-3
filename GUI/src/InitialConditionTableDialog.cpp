#include "InitialConditionTableDialog.h"
#include "DialogSizing.h"
#include "ThemeLoader.h"
#include <QPushButton>
#include "ProjectManager.h"
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QStyledItemDelegate>
#include <cmath>

namespace {
class NumericTextDelegate : public QStyledItemDelegate {
public:
  using QStyledItemDelegate::QStyledItemDelegate;

  QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem&, const QModelIndex&) const override {
    return new QLineEdit(parent);
  }

  void setEditorData(QWidget* editor, const QModelIndex& index) const override {
    static_cast<QLineEdit*>(editor)->setText(QString::number(index.data(Qt::EditRole).toDouble(), 'g', 17));
  }

  void setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const override {
    model->setData(index, static_cast<QLineEdit*>(editor)->text(), Qt::EditRole);
  }
};
}

InitialConditionTableDialog::InitialConditionTableDialog(QWidget* parent)
  : QDialog(parent) {
  setWindowTitle("Initial Conditions - All Nodes");
  setMinimumSize(520, 360);
  DialogSizing::rememberSize(this, "InitialConditions", QSize(800, 600));
  setModal(true);

  setupUI();
  loadTable();
}

void InitialConditionTableDialog::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setSpacing(10);
  mainLayout->setContentsMargins(10, 10, 10, 10);

  // Info label
  auto lblInfo = new QLabel(
      "View and edit initial conditions for all nodes. Double-click cells to modify values.",
      this);
  lblInfo->setWordWrap(true);
  Theme::setRole(lblInfo, "hintBox");
  mainLayout->addWidget(lblInfo);

  // Table
  tableNodes_ = new QTableWidget(this);
  tableNodes_->setItemDelegate(new NumericTextDelegate(tableNodes_));
  tableNodes_->setColumnCount(5);
  tableNodes_->setHorizontalHeaderLabels({
      "Node ID",
      "Head",
      "Flux",
      "Concentration",
      "Solute Flux"
  });

  // Configure table
  tableNodes_->horizontalHeader()->setStretchLastSection(true);
  tableNodes_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
  tableNodes_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
  tableNodes_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
  tableNodes_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
  tableNodes_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
  tableNodes_->setSelectionBehavior(QAbstractItemView::SelectRows);
  tableNodes_->setAlternatingRowColors(true);
  tableNodes_->setEditTriggers(QAbstractItemView::DoubleClicked |
                               QAbstractItemView::EditKeyPressed);

  mainLayout->addWidget(tableNodes_);

  // Dialog buttons
  auto* buttonBox = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  Theme::setRole(buttonBox->button(QDialogButtonBox::Ok), "primary");

  connect(buttonBox, &QDialogButtonBox::accepted, this, &InitialConditionTableDialog::accept);
  connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

  mainLayout->addWidget(buttonBox);

  // Connect table signal
  connect(tableNodes_, &QTableWidget::cellChanged,
          [this](const int row, const int column) {
            if (isLoading_)
              return;
            if (column == 0)
              return; // Node ID is read-only

            auto* item = tableNodes_->item(row, column);
            if (!item)
              return;

            bool ok;
            double value = item->data(Qt::DisplayRole).toDouble(&ok);
            const size_t cell = static_cast<size_t>(row) * 4 + (column - 1);

            // A bad entry reverts only its own cell: every other pending edit (and the baseline) stays.
            const bool negativeConcentration = ok && column == 3 && value < 0;
            if (!ok || !std::isfinite(value) || negativeConcentration) {
              QMessageBox::warning(this, "Invalid Value",
                                   negativeConcentration ? "Concentration cannot be negative."
                                                         : "Please enter a valid numeric value.");
              isLoading_ = true;
              item->setData(Qt::DisplayRole, shown_[cell]);
              isLoading_ = false;
              return;
            }
            shown_[cell] = value;
          });
}

void InitialConditionTableDialog::loadTable() {
  auto& gridData = Module::ProjectManager::instance().gridData();
  auto& icData = Module::ProjectManager::instance().initialConditionData();

  if (!gridData.grid()) {
    tableNodes_->setRowCount(0);
    return;
  }

  isLoading_ = true;

  int totalNodes = gridData.totalRefinedNodes();
  tableNodes_->setRowCount(totalNodes);
  baseline_.assign(static_cast<size_t>(totalNodes) * 4, 0.0);
  shown_ = baseline_;

  for (int nodeId = 0; nodeId < totalNodes; ++nodeId) {
    Model::State state = icData.getNodeState(nodeId);

    // Node ID (read-only)
    auto itemId = new QTableWidgetItem(QString::number(nodeId));
    itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
    tableNodes_->setItem(nodeId, 0, itemId);

    // Head
    auto itemHead = new QTableWidgetItem();
    itemHead->setData(Qt::DisplayRole, state.head().value_or(icData.uniformHead()));
    tableNodes_->setItem(nodeId, 1, itemHead);

    // Flux
    auto itemFlux = new QTableWidgetItem();
    itemFlux->setData(Qt::DisplayRole, state.flux().value_or(0.0));
    tableNodes_->setItem(nodeId, 2, itemFlux);

    // Concentration
    auto itemConc = new QTableWidgetItem();
    itemConc->setData(Qt::DisplayRole, state.concentration().value_or(icData.uniformConcentration()));
    tableNodes_->setItem(nodeId, 3, itemConc);

    // Solute Flux
    auto itemSoluteFlux = new QTableWidgetItem();
    itemSoluteFlux->setData(Qt::DisplayRole, state.soluteFlux().value_or(0.0));
    tableNodes_->setItem(nodeId, 4, itemSoluteFlux);

    for (int field = 0; field < 4; ++field)
      shown_[static_cast<size_t>(nodeId) * 4 + field] = baseline_[static_cast<size_t>(nodeId) * 4 + field] =
          tableNodes_->item(nodeId, field + 1)->data(Qt::DisplayRole).toDouble();
  }

  isLoading_ = false;
}

bool InitialConditionTableDialog::saveTable() const {
  std::vector<std::pair<long, Model::State>> edits;
  for (int row = 0; row < tableNodes_->rowCount(); ++row) {
    Model::State changed;
    bool any = false;
    for (int field = 0; field < 4; ++field) {
      const auto* item = tableNodes_->item(row, field + 1);
      bool ok = false;
      const double value = item ? item->data(Qt::DisplayRole).toDouble(&ok) : 0.0;
      if (!ok || value == baseline_[static_cast<size_t>(row) * 4 + field])
        continue;
      any = true;
      switch (field) {
        case 0: changed.setHead(value); break;
        case 1: changed.setFlux(value); break;
        case 2: changed.setConcentration(value); break;
        default: changed.setSoluteFlux(value); break;
      }
    }
    if (any)
      edits.emplace_back(tableNodes_->item(row, 0)->text().toLong(), changed);
  }
  return Module::ProjectManager::instance().applyNodeInitialEdits(edits);
}

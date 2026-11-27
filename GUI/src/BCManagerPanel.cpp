#include "BCManagerPanel.h"
#include "BCDefinitionDialog.h"
#include "ProjectManager.h"
#include "BoundaryConditionData.h"
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>

BCManagerPanel::BCManagerPanel(QWidget* parent)
  : QWidget(parent) {
  setupUI();
  refreshBCList();
}

void BCManagerPanel::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(5, 5, 5, 5);
  mainLayout->setSpacing(5);

  // Title
  auto* titleLabel = new QLabel("Boundary Conditions", this);
  QFont titleFont = titleLabel->font();
  titleFont.setPointSize(10);
  titleFont.setBold(true);
  titleLabel->setFont(titleFont);
  mainLayout->addWidget(titleLabel);

  // BC Table
  bcTable_ = new QTableWidget(this);
  bcTable_->setColumnCount(3);
  bcTable_->setHorizontalHeaderLabels({"Name", "Type", "Nodes"});
  bcTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
  bcTable_->setSelectionMode(QAbstractItemView::SingleSelection);
  bcTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  bcTable_->horizontalHeader()->setStretchLastSection(true);
  bcTable_->horizontalHeader()->setSectionResizeMode(COL_NAME, QHeaderView::Interactive);
  bcTable_->horizontalHeader()->setSectionResizeMode(COL_TYPE, QHeaderView::Interactive);
  bcTable_->setAlternatingRowColors(true);

  connect(bcTable_, &QTableWidget::itemSelectionChanged,
          this, &BCManagerPanel::onBCTableSelectionChanged);
  connect(bcTable_, &QTableWidget::cellDoubleClicked,
          this, &BCManagerPanel::onBCTableCellDoubleClicked);

  mainLayout->addWidget(bcTable_);

  // Button Layout
  auto* buttonLayout = new QHBoxLayout();
  buttonLayout->setSpacing(5);

  addButton_ = new QPushButton("Add", this);
  editButton_ = new QPushButton("Edit", this);
  deleteButton_ = new QPushButton("Delete", this);
  assignButton_ = new QPushButton("Assign", this);

  connect(addButton_, &QPushButton::clicked, this, &BCManagerPanel::onAddBCClicked);
  connect(editButton_, &QPushButton::clicked, this, &BCManagerPanel::onEditBCClicked);
  connect(deleteButton_, &QPushButton::clicked, this, &BCManagerPanel::onDeleteBCClicked);
  connect(assignButton_, &QPushButton::clicked, this, &BCManagerPanel::onAssignToNodesClicked);

  buttonLayout->addWidget(addButton_);
  buttonLayout->addWidget(editButton_);
  buttonLayout->addWidget(deleteButton_);
  buttonLayout->addWidget(assignButton_);

  mainLayout->addLayout(buttonLayout);

  // Initial button states
  editButton_->setEnabled(false);
  deleteButton_->setEnabled(false);
  assignButton_->setEnabled(false);
}

void BCManagerPanel::populateAssignCombo(QComboBox* combo) {
  if (!combo) return;

  // Save current selection
  int currentBCId = combo->currentData().toInt();

  // Block signals during update
  combo->blockSignals(true);

  // Clear and repopulate
  combo->clear();

  // Always add "(Remove BC)" option first
  combo->addItem("(Remove BC)", -1);
  combo->insertSeparator(1);

  // Add all BCs from ProjectManager
  auto& bcData = Module::ProjectManager::instance().bcData();
  const auto& allBCs = bcData.getAllBCs();

  for (const auto& bc : allBCs) {
    QString displayName = QString::fromStdString(bc.getName());

    // Get BC type for display
    QString typeStr = QString::fromStdString(Model::bcTypeToString(bc.getType()));
    QString fullName = QString("%1 (%2)").arg(displayName).arg(typeStr);

    combo->addItem(fullName, bc.getId());
  }

  // Restore selection if still valid
  int index = combo->findData(currentBCId);
  if (index >= 0) {
    combo->setCurrentIndex(index);
  } else {
    combo->setCurrentIndex(0); // Default to "(Remove BC)"
  }

  combo->blockSignals(false);
}

void BCManagerPanel::refreshBCList() const {
  updateBCTable();
}

void BCManagerPanel::updateBCTable() const {
  bcTable_->clearContents();
  bcTable_->setRowCount(0);

  auto& pm = Module::ProjectManager::instance();
  const auto& bcData = pm.bcData();
  const auto& allBCs = bcData.getAllBCs();

  // Get current stress for node counts
  const auto& stressData = pm.stressData();
  const Model::Stress* currentStress = stressData.getCurrentStress();

  bcTable_->setRowCount(static_cast<int>(allBCs.size()));

  for (size_t i = 0; i < allBCs.size(); ++i) {
    const auto& bc = allBCs[i];
    int row = static_cast<int>(i);

    // Name column with color indicator
    auto* nameItem = new QTableWidgetItem(QString::fromStdString(bc.getName()));
    unsigned char r, g, b;
    bc.getColor(r, g, b);
    QColor color(r, g, b);
    nameItem->setBackground(color);
    int brightness = (r * 299 + g * 587 + b * 114) / 1000;
    nameItem->setForeground(brightness > 128 ? Qt::black : Qt::white);
    bcTable_->setItem(row, COL_NAME, nameItem);

    // Type column
    auto* typeItem = new QTableWidgetItem(
        QString::fromStdString(Model::bcTypeToString(bc.getType())));
    bcTable_->setItem(row, COL_TYPE, typeItem);

    // Nodes column (count from current stress)
    int nodeCount = 0;
    if (currentStress) {
      nodeCount = bcData.countNodesWithBC(bc.getId(), currentStress->nodeBCAssignments);
    }
    auto* nodesItem = new QTableWidgetItem(QString::number(nodeCount));
    nodesItem->setTextAlignment(Qt::AlignCenter);
    bcTable_->setItem(row, COL_NODES, nodesItem);

    // Store BC ID in row data
    bcTable_->item(row, COL_NAME)->setData(Qt::UserRole, bc.getId());
  }

  // Adjust column widths
  bcTable_->resizeColumnToContents(COL_NAME);
  bcTable_->resizeColumnToContents(COL_TYPE);
  bcTable_->setColumnWidth(COL_NODES, 60);
}

int BCManagerPanel::getSelectedBCId() const {
  auto selectedItems = bcTable_->selectedItems();
  if (selectedItems.isEmpty()) {
    return -1;
  }

  int row = selectedItems.first()->row();
  return bcTable_->item(row, COL_NAME)->data(Qt::UserRole).toInt();
}

void BCManagerPanel::onAddBCClicked() {
  showBCDialog(-1);
}

void BCManagerPanel::onEditBCClicked() {
  int bcId = getSelectedBCId();
  if (bcId < 0) {
    return;
  }

  showBCDialog(bcId);
}

void BCManagerPanel::onDeleteBCClicked() {
  int bcId = getSelectedBCId();
  if (bcId < 0) {
    return;
  }

  auto& pm = Module::ProjectManager::instance();
  const auto* bc = pm.bcData().getBC(bcId);
  if (!bc) {
    return;
  }

  QString bcName = QString::fromStdString(bc->getName());

  // ✅ Count nodes across all stresses
  int nodeCount = 0;
  const auto& allStresses = pm.stressData().getAllStresses();
  for (const auto& stress : allStresses) {
    for (const auto& [nodeId, assignedBcId] : stress.nodeBCAssignments) {
      if (assignedBcId == bcId) {
        nodeCount++;
      }
    }
  }

  QString message = QString("Delete BC '%1'?").arg(bcName);
  if (nodeCount > 0) {
    message += QString("\n\nThis will remove BC assignments from %1 node(s) across all stresses.").arg(nodeCount);
  }

  auto reply = QMessageBox::question(this, "Delete BC", message, QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

  if (reply == QMessageBox::Yes) {
    // ✅ CORRECT: Use BoundaryConditionData API
    auto& bcData = pm.bcData();
    if (bcData.removeBC(bcId)) {
      // Module will emit bcsChanged() signal
      // MainWindow will call refreshBCList() automatically

      // ❌ REMOVE: refreshBCList();
      // ❌ REMOVE: emit bcDataChanged();
    } else {
      QMessageBox::warning(this, "Delete Failed", "Failed to delete boundary condition.");
    }
  }
}

void BCManagerPanel::onAssignToNodesClicked() {
  int bcId = getSelectedBCId();
  if (bcId < 0) {
    return;
  }

  emit assignBCRequested(bcId);
}

void BCManagerPanel::onBCTableSelectionChanged() {
  int bcId = getSelectedBCId();
  bool hasSelection = bcId >= 0;

  editButton_->setEnabled(hasSelection);
  deleteButton_->setEnabled(hasSelection);
  assignButton_->setEnabled(hasSelection);

  if (hasSelection) {
    emit bcSelectionChanged(bcId);
  }
}

void BCManagerPanel::onBCTableCellDoubleClicked(const int row, const int column) {
  Q_UNUSED(column);

  int bcId = bcTable_->item(row, COL_NAME)->data(Qt::UserRole).toInt();
  showBCDialog(bcId);
}

void BCManagerPanel::showBCDialog(const int bcId) {
  auto* dialog = new BCDefinitionDialog(bcId, this);

  if (dialog->exec() == QDialog::Accepted) {}

  dialog->deleteLater();
}

void BCManagerPanel::updateBCUsage(const std::map<long, int>& nodeBCMap) const {
  // Count nodes for each BC
  std::unordered_map<int, int> bcNodeCount;
  for (const auto& [nodeId, bcId] : nodeBCMap) {
    bcNodeCount[bcId]++;
  }

  // Update the table
  for (int row = 0; row < bcTable_->rowCount(); ++row) {
    int bcId = bcTable_->item(row, COL_NAME)->data(Qt::UserRole).toInt();
    int nodeCount = bcNodeCount[bcId];

    // Update node count
    bcTable_->item(row, COL_NODES)->setText(QString::number(nodeCount));

    // Optionally gray out unused BCs
    for (int col = 0; col < bcTable_->columnCount(); ++col) {
      if (auto* item = bcTable_->item(row, col)) {
        item->setForeground(nodeCount == 0 ? QColor(150, 150, 150) : Qt::black);
      }
    }
  }
}
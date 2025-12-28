#include "InitialConditionTableDialog.h"
#include "ProjectManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QLabel>
#include <QMessageBox>

InitialConditionTableDialog::InitialConditionTableDialog(QWidget* parent)
    : QDialog(parent) {
    setWindowTitle("Initial Conditions - All Nodes");
    setMinimumSize(800, 600);
    setModal(true);

    setupUI();
    loadTable();
}

void InitialConditionTableDialog::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // Info label
    QLabel* lblInfo = new QLabel(
        "View and edit initial conditions for all nodes. Double-click cells to modify values.",
        this);
    lblInfo->setWordWrap(true);
    lblInfo->setStyleSheet("QLabel { color: #666; font-style: italic; padding: 5px; }");
    mainLayout->addWidget(lblInfo);

    // Table
    tableNodes_ = new QTableWidget(this);
    tableNodes_->setColumnCount(5);
    tableNodes_->setHorizontalHeaderLabels({
        "Node ID",
        "Head (m)",
        "Flux (m/s)",
        "Concentration (mg/L)",
        "Solute Flux (mg/L/s)"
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

    connect(buttonBox, &QDialogButtonBox::accepted, this, &InitialConditionTableDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    mainLayout->addWidget(buttonBox);

    // Connect table signal
    connect(tableNodes_, &QTableWidget::cellChanged,
            [this](int row, int column) {
                if (isLoading_) return;
                if (column == 0) return; // Node ID is read-only

                auto* item = tableNodes_->item(row, column);
                if (!item) return;

                bool ok;
                double value = item->data(Qt::DisplayRole).toDouble(&ok);

                if (!ok) {
                    QMessageBox::warning(this, "Invalid Value",
                        "Please enter a valid numeric value.");
                    loadTable();
                    return;
                }

                // Validate concentration is non-negative
                if (column == 3 && value < 0) {
                    QMessageBox::warning(this, "Invalid Value",
                        "Concentration cannot be negative.");
                    loadTable();
                    return;
                }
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

    int totalNodes = gridData.totalNodes();
    tableNodes_->setRowCount(totalNodes);

    for (int nodeId = 0; nodeId < totalNodes; ++nodeId) {
        Model::State state = icData.getNodeState(nodeId);

        // Node ID (read-only)
        QTableWidgetItem* itemId = new QTableWidgetItem(QString::number(nodeId));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        itemId->setBackground(QColor(240, 240, 240));
        tableNodes_->setItem(nodeId, 0, itemId);

        // Head
        QTableWidgetItem* itemHead = new QTableWidgetItem();
        itemHead->setData(Qt::DisplayRole, state.head().value_or(icData.uniformHead()));
        tableNodes_->setItem(nodeId, 1, itemHead);

        // Flux
        QTableWidgetItem* itemFlux = new QTableWidgetItem();
        itemFlux->setData(Qt::DisplayRole, state.flux().value_or(0.0));
        tableNodes_->setItem(nodeId, 2, itemFlux);

        // Concentration
        QTableWidgetItem* itemConc = new QTableWidgetItem();
        itemConc->setData(Qt::DisplayRole, state.concentration().value_or(icData.uniformConcentration()));
        tableNodes_->setItem(nodeId, 3, itemConc);

        // Solute Flux
        QTableWidgetItem* itemSoluteFlux = new QTableWidgetItem();
        itemSoluteFlux->setData(Qt::DisplayRole, state.soluteFlux().value_or(0.0));
        tableNodes_->setItem(nodeId, 4, itemSoluteFlux);
    }

    isLoading_ = false;
}

void InitialConditionTableDialog::saveTable() {
    auto& icData = Module::ProjectManager::instance().initialConditionData();

    for (int row = 0; row < tableNodes_->rowCount(); ++row) {
        long nodeId = tableNodes_->item(row, 0)->text().toLong();

        Model::State state;

        // Read head
        if (auto* item = tableNodes_->item(row, 1)) {
            bool ok;
            double head = item->data(Qt::DisplayRole).toDouble(&ok);
            if (ok) state.setHead(head);
        }

        // Read flux
        if (auto* item = tableNodes_->item(row, 2)) {
            bool ok;
            double flux = item->data(Qt::DisplayRole).toDouble(&ok);
            if (ok) state.setFlux(flux);
        }

        // Read concentration
        if (auto* item = tableNodes_->item(row, 3)) {
            bool ok;
            double conc = item->data(Qt::DisplayRole).toDouble(&ok);
            if (ok) state.setConcentration(conc);
        }

        // Read solute flux
        if (auto* item = tableNodes_->item(row, 4)) {
            bool ok;
            double soluteFlux = item->data(Qt::DisplayRole).toDouble(&ok);
            if (ok) state.setSoluteFlux(soluteFlux);
        }

        state.setStatus(Model::State::Status::Initial);
        icData.setNodeState(nodeId, state);
    }
}
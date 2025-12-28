#include "LegendPanel.h"
#include "BoundaryConditionData.h"
#include <QVBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QColorDialog>
#include <QLabel>
#include <QTableWidgetItem>

LegendPanel::LegendPanel(QWidget* parent) : QWidget(parent) {
    auto layout = new QVBoxLayout(this);
    
    bcTable_ = new QTableWidget(0, 2);
    bcTable_->setHorizontalHeaderLabels({"BC Name", "Color"});
    bcTable_->verticalHeader()->setVisible(false);
    bcTable_->horizontalHeader()->setStretchLastSection(true);
    bcTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    matTable_ = new QTableWidget(0, 3);
    matTable_->setHorizontalHeaderLabels({"ID", "Name", "Color"});
    matTable_->verticalHeader()->setVisible(false);
    matTable_->horizontalHeader()->setStretchLastSection(true);
    matTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addWidget(new QLabel("<b>BC Legend</b>"));
    layout->addWidget(bcTable_);
    layout->addWidget(new QLabel("<b>Materials Legend</b>"));
    layout->addWidget(matTable_);
    layout->addStretch();

    // BC color changing
    connect(bcTable_, &QTableWidget::cellClicked, this, [this](int row, int col) {
        if (col != 1) return;
        QColor currentColor = bcTable_->item(row, 1)->background().color();
        QColor c = QColorDialog::getColor(currentColor, this, "Pick BC Color");
        if (!c.isValid()) return;
        
        int bcId = bcTable_->item(row, 0)->data(Qt::UserRole).toInt();
        emit signalBCColorChanged(bcId, c);
        bcTable_->item(row, 1)->setBackground(c);
    });
}

void LegendPanel::setBoundaryConditions(const std::vector<Model::BoundaryConditionDefinition>& bcs) {
    bcs_ = bcs;
    rebuildBC();
}

void LegendPanel::rebuildBC() {
    bcTable_->setRowCount(static_cast<int>(bcs_.size()));
    
    for (int r = 0; r < static_cast<int>(bcs_.size()); ++r) {
        const auto& bc = bcs_[r];
        
        // BC Name with type indicator
        QString typeStr = bc.isFlux ? " (Flux)" : " (Head)";
        QString displayName = QString::fromStdString(bc.name) + typeStr;
        
        auto* name = new QTableWidgetItem(displayName);
        name->setData(Qt::UserRole, bc.id);
        name->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        
        auto* col = new QTableWidgetItem("");
        col->setBackground(bc.color);
        col->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        col->setToolTip("Click to change color");
        
        bcTable_->setItem(r, 0, name);
        bcTable_->setItem(r, 1, col);
    }
}

void LegendPanel::setMaterials(const std::vector<MaterialDef>& defs) {
    defs_ = defs;
    rebuildMaterials();
}

void LegendPanel::rebuildMaterials() {
    matTable_->setRowCount(static_cast<int>(defs_.size()));
    
    for (int r = 0; r < static_cast<int>(defs_.size()); ++r) {
        const auto& m = defs_[r];
        
        auto* id   = new QTableWidgetItem(QString::number(m.id));
        id->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        id->setTextAlignment(Qt::AlignCenter);
        
        auto* name = new QTableWidgetItem(m.name);
        name->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        name->setToolTip("Edit name in Materials panel");
        
        auto* color = new QTableWidgetItem(m.color.name());
        color->setBackground(m.color);
        color->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        color->setTextAlignment(Qt::AlignCenter);
        color->setToolTip("Click to change color");
        
        matTable_->setItem(r, 0, id);
        matTable_->setItem(r, 1, name);
        matTable_->setItem(r, 2, color);
    }
}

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
    
    // BC Table - 2 columns (Name, Color)
    bcTable_ = new QTableWidget(0, 2);
    bcTable_->setHorizontalHeaderLabels({"BC Name", "Color"});
    bcTable_->verticalHeader()->setVisible(false);
    bcTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);  // Name stretches
    bcTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);    // Color fixed
    bcTable_->setColumnWidth(1, 60);  // Color column fixed width
    bcTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    bcTable_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    bcTable_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // Material Table - 2 columns (Name, Color) - REMOVED ID column
    matTable_ = new QTableWidget(0, 2);
    matTable_->setHorizontalHeaderLabels({"Name", "Color"});
    matTable_->verticalHeader()->setVisible(false);
    matTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);  // Name stretches
    matTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);    // Color fixed
    matTable_->setColumnWidth(1, 60);  // Color column fixed width
    matTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    matTable_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    matTable_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    layout->addWidget(new QLabel("<b>BC Legend</b>"));
    layout->addWidget(bcTable_);
    layout->addWidget(new QLabel("<b>Materials Legend</b>"));
    layout->addWidget(matTable_);
    layout->addStretch();

    // BC color changing
    connect(bcTable_, &QTableWidget::cellClicked, this, [this](int row, int col) {
        if (col != 1) return;  // Only color column
        QColor currentColor = bcTable_->item(row, 1)->background().color();
        QColor c = QColorDialog::getColor(currentColor, this, "Pick BC Color");
        if (!c.isValid()) return;
        
        int bcId = bcTable_->item(row, 0)->data(Qt::UserRole).toInt();
        emit signalBCColorChanged(bcId, c);
        bcTable_->item(row, 1)->setBackground(c);
    });
    
    // Material color changing
    connect(matTable_, &QTableWidget::cellClicked, this, [this](int row, int col) {
        if (col != 1) return;  // Only color column
        QColor currentColor = matTable_->item(row, 1)->background().color();
        QColor c = QColorDialog::getColor(currentColor, this, "Pick Material Color");
        if (!c.isValid()) return;
        
        int matId = matTable_->item(row, 0)->data(Qt::UserRole).toInt();
        emit signalMaterialColorChanged(matId, c);
        matTable_->item(row, 1)->setBackground(c);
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
        name->setData(Qt::UserRole, bc.id);  // Store ID in UserRole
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
        
        // REMOVED: ID column
        // Now only 2 columns: Name (column 0) and Color (column 1)
        
        auto* name = new QTableWidgetItem(m.name);
        name->setData(Qt::UserRole, m.id);  // Store ID in UserRole instead
        name->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        name->setToolTip("Edit name in Materials panel");
        
        auto* color = new QTableWidgetItem("");  // No text, just color
        color->setBackground(m.color);
        color->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        color->setToolTip("Click to change color");
        
        matTable_->setItem(r, 0, name);   // Column 0: Name
        matTable_->setItem(r, 1, color);  // Column 1: Color
    }
}

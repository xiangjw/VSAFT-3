#include "LegendPanel.h"
#include <QVBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QColorDialog>
#include <QLabel>
#include <QTableWidgetItem>

LegendPanel::LegendPanel(QWidget* parent) : QWidget(parent) {
    auto layout = new QVBoxLayout(this);
    bcTable_ = new QTableWidget(0, 2);
    bcTable_->setHorizontalHeaderLabels({"BC Type", "Color"});
    bcTable_->verticalHeader()->setVisible(false);
    bcTable_->horizontalHeader()->setStretchLastSection(true);

    matTable_ = new QTableWidget(0, 3);
    matTable_->setHorizontalHeaderLabels({"ID", "Name", "Color"});
    matTable_->verticalHeader()->setVisible(false);
    matTable_->horizontalHeader()->setStretchLastSection(true);

    layout->addWidget(new QLabel("BC Legend"));
    layout->addWidget(bcTable_);
    layout->addWidget(new QLabel("Materials Legend"));
    layout->addWidget(matTable_);
    layout->addStretch();

    rebuildBC();

    connect(bcTable_, &QTableWidget::cellClicked, this, [this](int row, int col) {
        if (col != 1) return;
        QColor c = QColorDialog::getColor(Qt::white, this, "Pick BC Color");
        if (!c.isValid()) return;
        BCType t = static_cast<BCType>(bcTable_->item(row, 0)->data(Qt::UserRole).toInt());
        emit signalBCColorChanged(t, c);
        bcTable_->item(row, 1)->setBackground(c);
    });

    connect(matTable_, &QTableWidget::cellClicked, this, [this](int row, int col) {
        if (col != 2) return;
        QColor c = QColorDialog::getColor(Qt::white, this, "Pick Material Color");
        if (!c.isValid()) return;
        int id = matTable_->item(row, 0)->text().toInt();
        emit signalMaterialColorChanged(id, c);
        matTable_->item(row, 2)->setBackground(c);
    });
}

void LegendPanel::rebuildBC() {
    struct Row { QString name; BCType type; QColor def; };
    std::vector<Row> rows = {
        {"Flux (Faces)", BCType::Flux, QColor(255,77,77)},
        {"No-Flow (Faces)", BCType::NoFlow, QColor(230,230,77)},
        {"Dirichlet Head (Faces)", BCType::DirichletHead, QColor(77,153,255)},
        {"Constant Head (Nodes)", BCType::DirichletHead, QColor(77,153,255)},
        {"Pumping Well (Nodes)", BCType::PumpingWell, QColor(51,255,128)}
    };
    bcTable_->setRowCount((int)rows.size());
    for (int r=0; r<(int)rows.size(); ++r) {
        auto* name = new QTableWidgetItem(rows[r].name);
        name->setData(Qt::UserRole, (int)rows[r].type);
        auto* col = new QTableWidgetItem("");
        col->setBackground(rows[r].def);
        bcTable_->setItem(r,0,name);
        bcTable_->setItem(r,1,col);
    }
}

void LegendPanel::setMaterials(const std::vector<MaterialDef>& defs) {
    defs_ = defs;
    rebuildMaterials();
}

void LegendPanel::rebuildMaterials() {
    matTable_->setRowCount((int)defs_.size());
    for (int r=0; r<(int)defs_.size(); ++r) {
        const auto& m = defs_[r];
        auto* id   = new QTableWidgetItem(QString::number(m.id));
        auto* name = new QTableWidgetItem(m.name);
        auto* color= new QTableWidgetItem("");
        color->setBackground(QColor::fromRgbF(0.2 + 0.1*r, 0.6, 0.8 - 0.1*r)); // placeholder palette
        matTable_->setItem(r,0,id);
        matTable_->setItem(r,1,name);
        matTable_->setItem(r,2,color);
    }
}

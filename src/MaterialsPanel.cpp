#include "MaterialsPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QCheckBox>
#include <QTableWidgetItem>

MaterialsPanel::MaterialsPanel(QWidget* parent) : QWidget(parent) {
    auto layout = new QVBoxLayout(this);

    materialsTable_ = new QTableWidget(0, 6);
    materialsTable_->setHorizontalHeaderLabels({"ID", "Name", "Kx", "Ky", "Kz", "Ss"});
    materialsTable_->horizontalHeader()->setStretchLastSection(true);
    materialsTable_->verticalHeader()->setVisible(false);
    materialsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    materialsTable_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    layout->addWidget(materialsTable_);

    auto toolsLayout = new QHBoxLayout;
    addMatBtn_ = new QPushButton("Add Material");
    removeMatBtn_ = new QPushButton("Remove Selected");
    toolsLayout->addWidget(addMatBtn_);
    toolsLayout->addWidget(removeMatBtn_);
    layout->addLayout(toolsLayout);

    pickCellsBtn_ = new QPushButton("Enable Cell Picking");
    clearSelectionBtn_ = new QPushButton("Clear Selection");
    selectionCountLabel_ = new QLabel("Selected cells: 0");
    layout->addWidget(pickCellsBtn_);
    layout->addWidget(clearSelectionBtn_);
    layout->addWidget(selectionCountLabel_);

    auto layerRow = new QHBoxLayout;
    axisCombo_ = new QComboBox; axisCombo_->addItems({"X", "Y", "Z"});
    sideCombo_ = new QComboBox; sideCombo_->addItems({"From Min", "From Max"});
    layersSpin_ = new QSpinBox; layersSpin_->setRange(1, 999); layersSpin_->setValue(1);
    selectLayersBtn_ = new QPushButton("Select Layers");
    layerRow->addWidget(new QLabel("Axis:"));
    layerRow->addWidget(axisCombo_);
    layerRow->addWidget(sideCombo_);
    layerRow->addWidget(new QLabel("Layers:"));
    layerRow->addWidget(layersSpin_);
    layerRow->addWidget(selectLayersBtn_);
    layout->addLayout(layerRow);

    auto assignRow = new QHBoxLayout;
    assignCombo_ = new QComboBox;
    assignBtn_ = new QPushButton("Assign to Selected");
    assignRow->addWidget(new QLabel("Assign Material:"));
    assignRow->addWidget(assignCombo_);
    assignRow->addWidget(assignBtn_);
    layout->addLayout(assignRow);

    visToggle_ = new QCheckBox("Visualize Materials on Surface");
    layout->addWidget(visToggle_);
    layout->addStretch();

    materials_.push_back({0, "Default", 1e-5, 1e-5, 1e-6, 1e-5});
    rebuildMaterialsTable();
    emitLibraryChanged();

    connect(addMatBtn_, &QPushButton::clicked, this, [this]{
        int newId = materials_.empty() ? 0 : (materials_.back().id + 1);
        materials_.push_back({newId, QString("Material %1").arg(newId), 1e-5, 1e-5, 1e-6, 1e-5});
        rebuildMaterialsTable();
        emitLibraryChanged();
    });
    connect(removeMatBtn_, &QPushButton::clicked, this, [this]{
        auto rows = materialsTable_->selectionModel()->selectedRows();
        if (rows.isEmpty()) return;
        for (int i = rows.count() - 1; i >= 0; --i) {
            int row = rows[i].row();
            materials_.erase(materials_.begin() + row);
        }
        rebuildMaterialsTable();
        emitLibraryChanged();
    });

    connect(pickCellsBtn_, &QPushButton::clicked, this, [this]{ emit signalStartCellPicking(); });
    connect(clearSelectionBtn_, &QPushButton::clicked, this, [this]{ emit signalClearCellSelection(); });

    connect(selectLayersBtn_, &QPushButton::clicked, this, [this]{
        Axis ax = Axis::X;
        if (axisCombo_->currentText() == "Y") ax = Axis::Y;
        else if (axisCombo_->currentText() == "Z") ax = Axis::Z;
        bool fromMin = sideCombo_->currentText().contains("Min");
        int layers = layersSpin_->value();
        emit signalSelectCellLayers(ax, fromMin, layers);
    });

    connect(assignBtn_, &QPushButton::clicked, this, [this]{ emit signalAssignMaterial(currentAssignMaterialId()); });
    connect(visToggle_, &QCheckBox::toggled, this, [this](bool on){ emit signalToggleMaterialVisualization(on); });

    connect(materialsTable_, &QTableWidget::itemChanged, this, [this]{
        for (int r = 0; r < materialsTable_->rowCount(); ++r) {
            materials_[r].id = materialsTable_->item(r, 0)->text().toInt();
            materials_[r].name = materialsTable_->item(r, 1)->text();
            materials_[r].Kx = materialsTable_->item(r, 2)->text().toDouble();
            materials_[r].Ky = materialsTable_->item(r, 3)->text().toDouble();
            materials_[r].Kz = materialsTable_->item(r, 4)->text().toDouble();
            materials_[r].Ss = materialsTable_->item(r, 5)->text().toDouble();
        }
        emitLibraryChanged();
        assignCombo_->clear();
        for (const auto& m: materials_) assignCombo_->addItem(QString("%1 (%2)").arg(m.name).arg(m.id), m.id);
    });
}

void MaterialsPanel::rebuildMaterialsTable() {
    materialsTable_->blockSignals(true);
    materialsTable_->setRowCount(static_cast<int>(materials_.size()));
    for (int r = 0; r < (int)materials_.size(); ++r) {
        const auto& m = materials_[r];
        auto mkItem = [this, r](int c, const QString& v) {
            auto* it = new QTableWidgetItem(v);
            it->setFlags(it->flags() | Qt::ItemIsEditable);
            materialsTable_->setItem(r, c, it);
        };
        mkItem(0, QString::number(m.id));
        mkItem(1, m.name);
        mkItem(2, QString::number(m.Kx, 'g', 10));
        mkItem(3, QString::number(m.Ky, 'g', 10));
        mkItem(4, QString::number(m.Kz, 'g', 10));
        mkItem(5, QString::number(m.Ss, 'g', 10));
    }
    materialsTable_->blockSignals(false);

    assignCombo_->clear();
    for (const auto& m: materials_) assignCombo_->addItem(QString("%1 (%2)").arg(m.name).arg(m.id), m.id);
}

void MaterialsPanel::emitLibraryChanged() { emit signalMaterialLibraryChanged(materials_); }
int MaterialsPanel::currentAssignMaterialId() const { return assignCombo_->currentData().toInt(); }

void MaterialsPanel::onCellPicked(long, double, double, double) {
    selectionCountLabel_->setText("Selected cells: (updated)");
}

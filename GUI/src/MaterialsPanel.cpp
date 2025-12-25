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
#include <QColorDialog>

MaterialsPanel::MaterialsPanel(std::vector<MaterialDef>* sharedMaterials, QWidget* parent) 
    : QWidget(parent), materials_(sharedMaterials) {
    
    auto layout = new QVBoxLayout(this);

    // Update table to have 7 columns instead of 6
    materialsTable_ = new QTableWidget(0, 7);
    materialsTable_->setHorizontalHeaderLabels({"Name", "Kx", "Ky", "Kz", "Ss", "Porosity", "Color"});
    materialsTable_->horizontalHeader()->setStretchLastSection(false);
    materialsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    materialsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    materialsTable_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Fixed);  // Color column is now 6
    materialsTable_->setColumnWidth(6, 100);
    materialsTable_->verticalHeader()->setVisible(false);
    materialsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    materialsTable_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked | QAbstractItemView::EditKeyPressed);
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

    boundariesToggle_ = new QCheckBox("Show cell boundaries (edges)");
    boundariesToggle_->setChecked(true);  // Set default to checked
    layout->addWidget(boundariesToggle_);

    layout->addStretch();

    // Initial table build from shared materials
    rebuildMaterialsTable();

    connect(addMatBtn_, &QPushButton::clicked, this, [this]{
        int newId = materials_->empty() ? 0 : (materials_->back().id + 1);
        QColor newColor = QColor::fromHsv((newId * 60) % 360, 180, 220);
        
        // Create MaterialDef with all required fields
        MaterialDef newMat;
        newMat.id = newId;
        newMat.name = QString("Material %1").arg(newId);
        newMat.Kx = 1e-5;
        newMat.Ky = 1e-5;
        newMat.Kz = 1e-6;
        newMat.Ss = 1e-5;
        newMat.porosity = 0.3;  // Add porosity
        newMat.color = newColor;
        
        materials_->push_back(newMat);
        rebuildMaterialsTable();
        notifyMaterialsModified();
    });
    
    connect(removeMatBtn_, &QPushButton::clicked, this, [this]{
        auto rows = materialsTable_->selectionModel()->selectedRows();
        if (rows.isEmpty()) return;
        for (int i = rows.count() - 1; i >= 0; --i) {
            int row = rows[i].row();
            materials_->erase(materials_->begin() + row);
        }
        rebuildMaterialsTable();
        notifyMaterialsModified();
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
    
    connect(boundariesToggle_, &QCheckBox::toggled, this, [this](bool on) { 
        emit signalToggleCellBoundaries(on);
    });

    // Handle cell clicks for color column
    connect(materialsTable_, &QTableWidget::cellClicked, this, [this](int row, int col){
        if (col == 6) { // Color column is now 6
            QColor currentColor = (*materials_)[row].color;
            QColor newColor = QColorDialog::getColor(currentColor, this, "Select Material Color");
            if (newColor.isValid() && newColor != currentColor) {
                (*materials_)[row].color = newColor;
                rebuildMaterialsTable();
                notifyMaterialsModified();
            }
        }
    });

    connect(materialsTable_, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* item){
        int row = item->row();
        int col = item->column();
        
        if (col == 6) return; // Skip color column (now at index 6)
        
        if (row >= 0 && row < static_cast<int>(materials_->size())) {
            switch (col) {
                case 0: (*materials_)[row].name = item->text(); break;
                case 1: (*materials_)[row].Kx = item->text().toDouble(); break;
                case 2: (*materials_)[row].Ky = item->text().toDouble(); break;
                case 3: (*materials_)[row].Kz = item->text().toDouble(); break;
                case 4: (*materials_)[row].Ss = item->text().toDouble(); break;
                case 5: (*materials_)[row].porosity = item->text().toDouble(); break;  // Add porosity
            }
            notifyMaterialsModified();
            assignCombo_->clear();
            for (const auto& m: *materials_) {
                assignCombo_->addItem(QString("%1 (%2)").arg(m.name).arg(m.id), m.id);
            }
        }
    });
}

void MaterialsPanel::rebuildMaterialsTable() {
    materialsTable_->blockSignals(true);
    materialsTable_->setRowCount(static_cast<int>(materials_->size()));
    for (int r = 0; r < (int)materials_->size(); ++r) {
        const auto& m = (*materials_)[r];
        auto mkItem = [this, r](int c, const QString& v) {
            auto* it = new QTableWidgetItem(v);
            it->setFlags(it->flags() | Qt::ItemIsEditable);
            materialsTable_->setItem(r, c, it);
        };
        mkItem(0, m.name);
        mkItem(1, QString::number(m.Kx, 'g', 10));
        mkItem(2, QString::number(m.Ky, 'g', 10));
        mkItem(3, QString::number(m.Kz, 'g', 10));
        mkItem(4, QString::number(m.Ss, 'g', 10));
        mkItem(5, QString::number(m.porosity, 'g', 10));  // Add porosity column
        
        // Color column is now at index 6
        auto* colorItem = new QTableWidgetItem();
        colorItem->setBackground(m.color);
        colorItem->setText(m.color.name());
        colorItem->setFlags(colorItem->flags() & ~Qt::ItemIsEditable);
        colorItem->setTextAlignment(Qt::AlignCenter);
        materialsTable_->setItem(r, 6, colorItem);  // Changed from 5 to 6
    }
    materialsTable_->blockSignals(false);

    assignCombo_->clear();
    for (const auto& m: *materials_) {
        assignCombo_->addItem(QString("%1 (%2)").arg(m.name).arg(m.id), m.id);
    }
}

void MaterialsPanel::refreshTable() {
    rebuildMaterialsTable();
}

void MaterialsPanel::notifyMaterialsModified() {
    emit signalMaterialsModified();
}

int MaterialsPanel::currentAssignMaterialId() const { 
    return assignCombo_->currentData().toInt(); 
}

void MaterialsPanel::onCellPicked(long, double, double, double) {
    selectionCountLabel_->setText("Selected cells: (updated)");
}

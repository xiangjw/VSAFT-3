#include "GridPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QDoubleSpinBox>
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
    mainLayout->setSpacing(5);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // ========== Grid Summary Section ==========
    summaryGroup_ = new QGroupBox("Grid Information", this);
    auto* summaryLayout = new QVBoxLayout(summaryGroup_);

    lblGridDimensions_ = new QLabel("Dimensions: No grid", this);
    lblTotalCells_ = new QLabel("Total Cells: 0", this);
    lblDomainSize_ = new QLabel("Domain Size: 0.0 × 0.0 × 0.0 m", this);
    lblMinCellSize_ = new QLabel("Min Cell: --", this);
    lblMaxCellSize_ = new QLabel("Max Cell: --", this);

    QFont font = lblGridDimensions_->font();
    font.setPointSize(9);
    lblGridDimensions_->setFont(font);
    lblTotalCells_->setFont(font);
    lblDomainSize_->setFont(font);
    lblMinCellSize_->setFont(font);
    lblMaxCellSize_->setFont(font);

    summaryLayout->addWidget(lblGridDimensions_);
    summaryLayout->addWidget(lblTotalCells_);
    summaryLayout->addWidget(lblDomainSize_);
    summaryLayout->addWidget(lblMinCellSize_);
    summaryLayout->addWidget(lblMaxCellSize_);

    mainLayout->addWidget(summaryGroup_);

    // ========== Quick Grid Creation Section ==========
    createGroup_ = new QGroupBox("Create Uniform Grid", this);
    auto* createLayout = new QVBoxLayout(createGroup_);

    // NX, NY, NZ
    auto* nLayout = new QHBoxLayout();
    nLayout->addWidget(new QLabel("NX:", this));
    spinNX_ = new QSpinBox(this);
    spinNX_->setRange(1, 500);
    spinNX_->setValue(10);
    nLayout->addWidget(spinNX_);

    nLayout->addWidget(new QLabel("NY:", this));
    spinNY_ = new QSpinBox(this);
    spinNY_->setRange(1, 500);
    spinNY_->setValue(10);
    nLayout->addWidget(spinNY_);

    nLayout->addWidget(new QLabel("NZ:", this));
    spinNZ_ = new QSpinBox(this);
    spinNZ_->setRange(1, 200);
    spinNZ_->setValue(5);
    nLayout->addWidget(spinNZ_);

    createLayout->addLayout(nLayout);

    // DX, DY, DZ
    auto* dLayout = new QHBoxLayout();
    dLayout->addWidget(new QLabel("ΔX:", this));
    spinDX_ = new QDoubleSpinBox(this);
    spinDX_->setRange(0.001, 1e6);
    spinDX_->setDecimals(3);
    spinDX_->setValue(1.0);
    spinDX_->setSuffix(" m");
    dLayout->addWidget(spinDX_);

    dLayout->addWidget(new QLabel("ΔY:", this));
    spinDY_ = new QDoubleSpinBox(this);
    spinDY_->setRange(0.001, 1e6);
    spinDY_->setDecimals(3);
    spinDY_->setValue(1.0);
    spinDY_->setSuffix(" m");
    dLayout->addWidget(spinDY_);

    dLayout->addWidget(new QLabel("ΔZ:", this));
    spinDZ_ = new QDoubleSpinBox(this);
    spinDZ_->setRange(0.001, 1e6);
    spinDZ_->setDecimals(3);
    spinDZ_->setValue(1.0);
    spinDZ_->setSuffix(" m");
    dLayout->addWidget(spinDZ_);

    createLayout->addLayout(dLayout);

    btnCreateGrid_ = new QPushButton("Create Grid", this);
    btnCreateGrid_->setMinimumHeight(32);
    connect(btnCreateGrid_, &QPushButton::clicked, this, &GridPanel::onCreateUniformGrid);
    createLayout->addWidget(btnCreateGrid_);

    mainLayout->addWidget(createGroup_);

    // ========== Cell Spacing Editor Section ==========
    spacingGroup_ = new QGroupBox("Edit Cell Spacing", this);
    auto* spacingLayout = new QVBoxLayout(spacingGroup_);

    auto* dirButtonLayout = new QHBoxLayout();
    btnEditX_ = new QPushButton("Edit X Spacing", this);
    btnEditY_ = new QPushButton("Edit Y Spacing", this);
    btnEditZ_ = new QPushButton("Edit Z Spacing", this);

    connect(btnEditX_, &QPushButton::clicked, this, &GridPanel::onEditXSpacing);
    connect(btnEditY_, &QPushButton::clicked, this, &GridPanel::onEditYSpacing);
    connect(btnEditZ_, &QPushButton::clicked, this, &GridPanel::onEditZSpacing);

    dirButtonLayout->addWidget(btnEditX_);
    dirButtonLayout->addWidget(btnEditY_);
    dirButtonLayout->addWidget(btnEditZ_);
    spacingLayout->addLayout(dirButtonLayout);

    // Spacing table
    spacingTable_ = new QTableWidget(0, 3, this);
    spacingTable_->setHorizontalHeaderLabels({"Layer", "Size (m)", "Refinement"});
    spacingTable_->horizontalHeader()->setStretchLastSection(true);
    spacingTable_->setMaximumHeight(200);
    spacingTable_->setVisible(false);
    spacingLayout->addWidget(spacingTable_);

    // Apply/Reset buttons
    auto* buttonLayout = new QHBoxLayout();
    btnApplySpacing_ = new QPushButton("Apply", this);
    btnResetSpacing_ = new QPushButton("Reset", this);
    btnApplySpacing_->setEnabled(false);
    btnResetSpacing_->setEnabled(false);

    connect(btnApplySpacing_, &QPushButton::clicked, this, &GridPanel::onApplySpacing);
    connect(btnResetSpacing_, &QPushButton::clicked, this, &GridPanel::onResetSpacing);

    buttonLayout->addWidget(btnApplySpacing_);
    buttonLayout->addWidget(btnResetSpacing_);
    spacingLayout->addLayout(buttonLayout);

    mainLayout->addWidget(spacingGroup_);

    // ========== Refinement Section ==========
    refineGroup_ = new QGroupBox("Refine Grid", this);
    auto* refineLayout = new QVBoxLayout(refineGroup_);

    // Refinement button
    btnRefineGrid_ = new QPushButton("Refine Selected Layers", this);
    btnRefineGrid_->setMinimumHeight(32);
    connect(btnRefineGrid_, &QPushButton::clicked, this, &GridPanel::onRefineGrid);
    refineLayout->addWidget(btnRefineGrid_);

    // Update refinement info label
    auto* infoLabel = new QLabel(
        "Refine specific layers by splitting cells.\n"
        "Refined cells automatically inherit the material from their parent cell.", this);
    infoLabel->setWordWrap(true);
    infoLabel->setStyleSheet("QLabel { color: #0066cc; font-size: 9pt; background-color: #e3f2fd; padding: 5px; border-radius: 3px; }");
    refineLayout->addWidget(infoLabel);

    // Add visual example
    auto* exampleGroup = new QGroupBox("Example", this);
    auto* exampleLayout = new QVBoxLayout(exampleGroup);
    
    auto* exampleLabel = new QLabel(
        "<b>Before Refinement:</b><br>"
        "Cell 5: Material A (10m)<br><br>"
        "<b>After Refinement (×2):</b><br>"
        "Cell 10: Material A (5m)<br>"
        "Cell 11: Material A (5m)<br><br>"
        "<i>Both new cells inherit Material A</i>", this);
    exampleLabel->setWordWrap(true);
    exampleLabel->setStyleSheet("QLabel { background-color: #f9f9f9; padding: 8px; border: 1px solid #ddd; border-radius: 3px; }");
    exampleLayout->addWidget(exampleLabel);
    
    refineLayout->addWidget(exampleGroup);

    mainLayout->addWidget(refineGroup_);

    mainLayout->addStretch();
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
    updateGridInfo();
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

void GridPanel::showSpacingEditor(char direction, const QString& title) {
    currentDirection_ = direction;
    spacingGroup_->setTitle(title);

    std::vector<double>* spacing = nullptr;
    int count = 0;

    if (direction == 'X') {
        spacing = &xSpacing_;
        count = nx_;
    } else if (direction == 'Y') {
        spacing = &ySpacing_;
        count = ny_;
    } else {
        spacing = &zSpacing_;
        count = nz_;
    }

    if (spacing->empty()) {
        QMessageBox::information(this, "No Grid", 
            "Please create a grid first before editing spacing.");
        return;
    }

    // Populate table
    spacingTable_->setRowCount(count);
    for (int i = 0; i < count; ++i) {
        // Layer number
        auto* itemLayer = new QTableWidgetItem(QString::number(i + 1));
        itemLayer->setFlags(itemLayer->flags() & ~Qt::ItemIsEditable);
        spacingTable_->setItem(i, 0, itemLayer);

        // Size
        auto* itemSize = new QTableWidgetItem(QString::number((*spacing)[i], 'f', 3));
        spacingTable_->setItem(i, 1, itemSize);

        // Refinement level
        auto* itemRefine = new QTableWidgetItem("1");
        spacingTable_->setItem(i, 2, itemRefine);
    }

    spacingTable_->setVisible(true);
    btnApplySpacing_->setEnabled(true);
    btnResetSpacing_->setEnabled(true);
}

void GridPanel::onApplySpacing() {
    std::vector<double> newSpacing;
    int rowCount = spacingTable_->rowCount();

    for (int i = 0; i < rowCount; ++i) {
        bool ok;
        double size = spacingTable_->item(i, 1)->text().toDouble(&ok);
        if (!ok || size <= 0.0) {
            QMessageBox::warning(this, "Invalid Input",
                QString("Invalid size value at layer %1").arg(i + 1));
            return;
        }
        newSpacing.push_back(size);
    }

    // Update internal spacing
    if (currentDirection_ == 'X') {
        xSpacing_ = newSpacing;
    } else if (currentDirection_ == 'Y') {
        ySpacing_ = newSpacing;
    } else {
        zSpacing_ = newSpacing;
    }

    emit signalUpdateSpacing(currentDirection_, newSpacing);
    updateGridInfo();

    QMessageBox::information(this, "Success", 
        QString("%1-direction spacing updated successfully").arg(currentDirection_));
}

void GridPanel::onResetSpacing() {
    showSpacingEditor(currentDirection_, spacingGroup_->title());
}

void GridPanel::onRefineGrid() {
    // Get current direction and selected layers from the table
    if (!spacingTable_->isVisible()) {
        QMessageBox::information(this, "No Direction Selected",
            "Please select a direction (X, Y, or Z) first using the 'Edit Spacing' buttons.");
        return;
    }

    // Get selected rows
    QList<QTableWidgetItem*> selectedItems = spacingTable_->selectedItems();
    if (selectedItems.isEmpty()) {
        QMessageBox::information(this, "No Layers Selected",
            "Please select layers to refine in the table.");
        return;
    }

    // Extract unique row indices
    QSet<int> selectedRows;
    for (QTableWidgetItem* item : selectedItems) {
        selectedRows.insert(item->row());
    }

    // Get refinement level from the first selected row
    if (selectedRows.isEmpty()) {
        return;
    }

    int firstRow = *selectedRows.begin();
    bool ok;
    int refinementLevel = spacingTable_->item(firstRow, 2)->text().toInt(&ok);
    if (!ok || refinementLevel < 1) {
        QMessageBox::warning(this, "Invalid Refinement",
            "Please enter a valid refinement level (1 or higher).");
        return;
    }

    // Apply refinement to each selected layer
    for (int row : selectedRows) {
        emit signalRefineLayer(currentDirection_, row, refinementLevel);
    }

    QMessageBox::information(this, "Refinement Applied",
        QString("Refined %1 layer(s) in %2-direction with level %3")
            .arg(selectedRows.size())
            .arg(currentDirection_)
            .arg(refinementLevel));
    
    updateGridInfo();
}

void GridPanel::updateGridInfo() {
    if (xSpacing_.empty() || ySpacing_.empty() || zSpacing_.empty()) {
        lblGridDimensions_->setText("Dimensions: No grid");
        lblTotalCells_->setText("Total Cells: 0");
        lblDomainSize_->setText("Domain Size: 0.0 × 0.0 × 0.0 m");
        lblMinCellSize_->setText("Min Cell: --");
        lblMaxCellSize_->setText("Max Cell: --");
        return;
    }

    // Calculate statistics
    int totalCells = nx_ * ny_ * nz_;

    double domainX = 0.0, domainY = 0.0, domainZ = 0.0;
    for (double dx : xSpacing_) domainX += dx;
    for (double dy : ySpacing_) domainY += dy;
    for (double dz : zSpacing_) domainZ += dz;

    double minCell = std::min({*std::min_element(xSpacing_.begin(), xSpacing_.end()),
                                *std::min_element(ySpacing_.begin(), ySpacing_.end()),
                                *std::min_element(zSpacing_.begin(), zSpacing_.end())});

    double maxCell = std::max({*std::max_element(xSpacing_.begin(), xSpacing_.end()),
                                *std::max_element(ySpacing_.begin(), ySpacing_.end()),
                                *std::max_element(zSpacing_.begin(), zSpacing_.end())});

    // Update labels
    lblGridDimensions_->setText(QString("Dimensions: %1 × %2 × %3").arg(nx_).arg(ny_).arg(nz_));
    lblTotalCells_->setText(QString("Total Cells: %1").arg(totalCells));
    lblDomainSize_->setText(QString("Domain Size: %1 × %2 × %3 m")
        .arg(domainX, 0, 'f', 2).arg(domainY, 0, 'f', 2).arg(domainZ, 0, 'f', 2));
    lblMinCellSize_->setText(QString("Min Cell: %1 m").arg(minCell, 0, 'f', 3));
    lblMaxCellSize_->setText(QString("Max Cell: %1 m").arg(maxCell, 0, 'f', 3));
}
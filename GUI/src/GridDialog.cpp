#include "GridDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QTableWidget>
#include <QTabWidget>
#include <QRadioButton>
#include <QLineEdit>
#include <QFileDialog>
#include <QMessageBox>
#include <QHeaderView>
#include <QInputDialog>
#include <cmath>

GridDialog::GridDialog(QWidget* parent) : QDialog(parent) {
    setupUI();
    setWindowTitle("Grid Configuration");
    setModal(true);
    resize(700, 600);
}

void GridDialog::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    
    // Tab widget for different grid types
    tabWidget_ = new QTabWidget(this);
    createUniformTab();
    createVariableTab();
    createFromFileTab();
    mainLayout->addWidget(tabWidget_);
    
    // Origin section (shared)
    auto* originGroup = new QGroupBox("Grid Origin", this);
    auto* originLayout = new QHBoxLayout(originGroup);
    
    originLayout->addWidget(new QLabel("X:", this));
    spinOriginX_ = new QDoubleSpinBox(this);
    spinOriginX_->setRange(-1e9, 1e9);
    spinOriginX_->setDecimals(3);
    spinOriginX_->setValue(0.0);
    spinOriginX_->setSuffix(" m");
    originLayout->addWidget(spinOriginX_);
    
    originLayout->addWidget(new QLabel("Y:", this));
    spinOriginY_ = new QDoubleSpinBox(this);
    spinOriginY_->setRange(-1e9, 1e9);
    spinOriginY_->setDecimals(3);
    spinOriginY_->setValue(0.0);
    spinOriginY_->setSuffix(" m");
    originLayout->addWidget(spinOriginY_);
    
    originLayout->addWidget(new QLabel("Z:", this));
    spinOriginZ_ = new QDoubleSpinBox(this);
    spinOriginZ_->setRange(-1e9, 1e9);
    spinOriginZ_->setDecimals(3);
    spinOriginZ_->setValue(0.0);
    spinOriginZ_->setSuffix(" m");
    originLayout->addWidget(spinOriginZ_);
    
    mainLayout->addWidget(originGroup);
    
    // Summary label
    lblSummary_ = new QLabel("Total cells: 0", this);
    lblSummary_->setStyleSheet("QLabel { background-color: #f0f0f0; padding: 5px; border: 1px solid #ccc; }");
    mainLayout->addWidget(lblSummary_);
    
    // Buttons
    auto* buttonLayout = new QHBoxLayout();
    btnOK_ = new QPushButton("OK", this);
    btnCancel_ = new QPushButton("Cancel", this);
    
    connect(btnOK_, &QPushButton::clicked, this, &GridDialog::onValidateAndAccept);
    connect(btnCancel_, &QPushButton::clicked, this, &QDialog::reject);
    
    buttonLayout->addStretch();
    buttonLayout->addWidget(btnOK_);
    buttonLayout->addWidget(btnCancel_);
    mainLayout->addLayout(buttonLayout);
}

void GridDialog::createUniformTab() {
    auto* uniformWidget = new QWidget(this);
    auto* layout = new QVBoxLayout(uniformWidget);
    
    auto* infoLabel = new QLabel(
        "Create a uniform grid with constant cell spacing in each direction.", this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Grid dimensions
    auto* dimGroup = new QGroupBox("Grid Dimensions", this);
    auto* dimLayout = new QGridLayout(dimGroup);
    
    dimLayout->addWidget(new QLabel("Number of cells in X:", this), 0, 0);
    spinNX_ = new QSpinBox(this);
    spinNX_->setRange(1, 500);
    spinNX_->setValue(10);
    dimLayout->addWidget(spinNX_, 0, 1);
    
    dimLayout->addWidget(new QLabel("Number of cells in Y:", this), 1, 0);
    spinNY_ = new QSpinBox(this);
    spinNY_->setRange(1, 500);
    spinNY_->setValue(10);
    dimLayout->addWidget(spinNY_, 1, 1);
    
    dimLayout->addWidget(new QLabel("Number of cells in Z:", this), 2, 0);
    spinNZ_ = new QSpinBox(this);
    spinNZ_->setRange(1, 200);
    spinNZ_->setValue(5);
    dimLayout->addWidget(spinNZ_, 2, 1);
    
    layout->addWidget(dimGroup);
    
    // Cell sizes
    auto* sizeGroup = new QGroupBox("Cell Spacing", this);
    auto* sizeLayout = new QGridLayout(sizeGroup);
    
    sizeLayout->addWidget(new QLabel("Cell size in X (ΔX):", this), 0, 0);
    spinDX_ = new QDoubleSpinBox(this);
    spinDX_->setRange(0.001, 1e6);
    spinDX_->setDecimals(3);
    spinDX_->setValue(1.0);
    spinDX_->setSuffix(" m");
    sizeLayout->addWidget(spinDX_, 0, 1);
    
    sizeLayout->addWidget(new QLabel("Cell size in Y (ΔY):", this), 1, 0);
    spinDY_ = new QDoubleSpinBox(this);
    spinDY_->setRange(0.001, 1e6);
    spinDY_->setDecimals(3);
    spinDY_->setValue(1.0);
    spinDY_->setSuffix(" m");
    sizeLayout->addWidget(spinDY_, 1, 1);
    
    sizeLayout->addWidget(new QLabel("Cell size in Z (ΔZ):", this), 2, 0);
    spinDZ_ = new QDoubleSpinBox(this);
    spinDZ_->setRange(0.001, 1e6);
    spinDZ_->setDecimals(3);
    spinDZ_->setValue(1.0);
    spinDZ_->setSuffix(" m");
    sizeLayout->addWidget(spinDZ_, 2, 1);
    
    layout->addWidget(sizeGroup);
    
    // Update summary when values change
    connect(spinNX_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() {
        lblSummary_->setText(QString("Total cells: %1 | Domain: %2 × %3 × %4 m")
            .arg(spinNX_->value() * spinNY_->value() * spinNZ_->value())
            .arg(spinNX_->value() * spinDX_->value(), 0, 'f', 1)
            .arg(spinNY_->value() * spinDY_->value(), 0, 'f', 1)
            .arg(spinNZ_->value() * spinDZ_->value(), 0, 'f', 1));
    });
    connect(spinNY_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() {
        lblSummary_->setText(QString("Total cells: %1 | Domain: %2 × %3 × %4 m")
            .arg(spinNX_->value() * spinNY_->value() * spinNZ_->value())
            .arg(spinNX_->value() * spinDX_->value(), 0, 'f', 1)
            .arg(spinNY_->value() * spinDY_->value(), 0, 'f', 1)
            .arg(spinNZ_->value() * spinDZ_->value(), 0, 'f', 1));
    });
    connect(spinNZ_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() {
        lblSummary_->setText(QString("Total cells: %1 | Domain: %2 × %3 × %4 m")
            .arg(spinNX_->value() * spinNY_->value() * spinNZ_->value())
            .arg(spinNX_->value() * spinDX_->value(), 0, 'f', 1)
            .arg(spinNY_->value() * spinDY_->value(), 0, 'f', 1)
            .arg(spinNZ_->value() * spinDZ_->value(), 0, 'f', 1));
    });
    
    layout->addStretch();
    tabWidget_->addTab(uniformWidget, "Uniform Grid");
}

void GridDialog::createVariableTab() {
    auto* varWidget = new QWidget(this);
    auto* layout = new QVBoxLayout(varWidget);
    
    auto* infoLabel = new QLabel(
        "Create a grid with variable cell spacing. Generate spacing patterns or enter manually.", this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Number of cells
    auto* countLayout = new QHBoxLayout();
    countLayout->addWidget(new QLabel("NX:", this));
    spinVarNX_ = new QSpinBox(this);
    spinVarNX_->setRange(1, 500);
    spinVarNX_->setValue(10);
    countLayout->addWidget(spinVarNX_);
    
    countLayout->addWidget(new QLabel("NY:", this));
    spinVarNY_ = new QSpinBox(this);
    spinVarNY_->setRange(1, 500);
    spinVarNY_->setValue(10);
    countLayout->addWidget(spinVarNY_);
    
    countLayout->addWidget(new QLabel("NZ:", this));
    spinVarNZ_ = new QSpinBox(this);
    spinVarNZ_->setRange(1, 200);
    spinVarNZ_->setValue(5);
    countLayout->addWidget(spinVarNZ_);
    countLayout->addStretch();
    
    layout->addLayout(countLayout);
    
    // Spacing tables in tabs
    auto* spacingTabs = new QTabWidget(this);
    
    // X spacing
    auto* xWidget = new QWidget(this);
    auto* xLayout = new QVBoxLayout(xWidget);
    tableXSpacing_ = new QTableWidget(0, 2, this);
    tableXSpacing_->setHorizontalHeaderLabels({"Layer", "Size (m)"});
    tableXSpacing_->horizontalHeader()->setStretchLastSection(true);
    xLayout->addWidget(tableXSpacing_);
    btnGenerateX_ = new QPushButton("Generate Pattern...", this);
    connect(btnGenerateX_, &QPushButton::clicked, this, [this]() { generateVariableSpacing('X'); });
    xLayout->addWidget(btnGenerateX_);
    spacingTabs->addTab(xWidget, "X Spacing");
    
    // Y spacing
    auto* yWidget = new QWidget(this);
    auto* yLayout = new QVBoxLayout(yWidget);
    tableYSpacing_ = new QTableWidget(0, 2, this);
    tableYSpacing_->setHorizontalHeaderLabels({"Layer", "Size (m)"});
    tableYSpacing_->horizontalHeader()->setStretchLastSection(true);
    yLayout->addWidget(tableYSpacing_);
    btnGenerateY_ = new QPushButton("Generate Pattern...", this);
    connect(btnGenerateY_, &QPushButton::clicked, this, [this]() { generateVariableSpacing('Y'); });
    yLayout->addWidget(btnGenerateY_);
    spacingTabs->addTab(yWidget, "Y Spacing");
    
    // Z spacing
    auto* zWidget = new QWidget(this);
    auto* zLayout = new QVBoxLayout(zWidget);
    tableZSpacing_ = new QTableWidget(0, 2, this);
    tableZSpacing_->setHorizontalHeaderLabels({"Layer", "Size (m)"});
    tableZSpacing_->horizontalHeader()->setStretchLastSection(true);
    zLayout->addWidget(tableZSpacing_);
    btnGenerateZ_ = new QPushButton("Generate Pattern...", this);
    connect(btnGenerateZ_, &QPushButton::clicked, this, [this]() { generateVariableSpacing('Z'); });
    zLayout->addWidget(btnGenerateZ_);
    spacingTabs->addTab(zWidget, "Z Spacing");
    
    layout->addWidget(spacingTabs);
    
    tabWidget_->addTab(varWidget, "Variable Grid");
}

void GridDialog::createFromFileTab() {
    auto* fileWidget = new QWidget(this);
    auto* layout = new QVBoxLayout(fileWidget);
    
    auto* infoLabel = new QLabel(
        "Load grid configuration from a file (CSV or text format).", this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    auto* fileLayout = new QHBoxLayout();
    fileLayout->addWidget(new QLabel("File:", this));
    editFilePath_ = new QLineEdit(this);
    editFilePath_->setPlaceholderText("Select a grid file...");
    fileLayout->addWidget(editFilePath_);
    
    btnBrowseFile_ = new QPushButton("Browse...", this);
    connect(btnBrowseFile_, &QPushButton::clicked, this, [this]() {
        QString fileName = QFileDialog::getOpenFileName(this, "Select Grid File",
            QString(), "Text Files (*.txt *.csv);;All Files (*.*)");
        if (!fileName.isEmpty()) {
            editFilePath_->setText(fileName);
            // TODO: Parse file and update lblFileInfo_
        }
    });
    fileLayout->addWidget(btnBrowseFile_);
    layout->addLayout(fileLayout);
    
    lblFileInfo_ = new QLabel("No file selected", this);
    lblFileInfo_->setStyleSheet("QLabel { background-color: #f9f9f9; padding: 10px; border: 1px solid #ddd; }");
    layout->addWidget(lblFileInfo_);
    
    layout->addStretch();
    tabWidget_->addTab(fileWidget, "From File");
}

void GridDialog::generateVariableSpacing(char direction) {
    QTableWidget* table = nullptr;
    int count = 0;
    
    if (direction == 'X') {
        table = tableXSpacing_;
        count = spinVarNX_->value();
    } else if (direction == 'Y') {
        table = tableYSpacing_;
        count = spinVarNY_->value();
    } else {
        table = tableZSpacing_;
        count = spinVarNZ_->value();
    }
    
    QStringList items = {"Uniform", "Graded (Fine to Coarse)", "Graded (Coarse to Fine)", "Custom"};
    bool ok;
    QString item = QInputDialog::getItem(this, "Generate Spacing Pattern",
        QString("Select spacing pattern for %1 direction:").arg(direction), items, 0, false, &ok);
    
    if (!ok) return;
    
    table->setRowCount(count);
    
    if (item == "Uniform") {
        double size = QInputDialog::getDouble(this, "Uniform Spacing",
            "Enter uniform cell size (m):", 1.0, 0.001, 1e6, 3, &ok);
        if (!ok) return;
        
        for (int i = 0; i < count; ++i) {
            table->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
            table->setItem(i, 1, new QTableWidgetItem(QString::number(size, 'f', 3)));
        }
    } else if (item.startsWith("Graded")) {
        double minSize = QInputDialog::getDouble(this, "Graded Spacing",
            "Enter minimum cell size (m):", 0.5, 0.001, 1e6, 3, &ok);
        if (!ok) return;
        
        double maxSize = QInputDialog::getDouble(this, "Graded Spacing",
            "Enter maximum cell size (m):", 2.0, 0.001, 1e6, 3, &ok);
        if (!ok) return;
        
        bool fineToCoarse = item.contains("Fine to Coarse");
        
        for (int i = 0; i < count; ++i) {
            double fraction = static_cast<double>(i) / (count - 1);
            double size = fineToCoarse ? 
                minSize + (maxSize - minSize) * fraction :
                maxSize - (maxSize - minSize) * fraction;
            
            table->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
            table->setItem(i, 1, new QTableWidgetItem(QString::number(size, 'f', 3)));
        }
    }
}

void GridDialog::onValidateAndAccept() {
    if (validateInput()) {
        gridType_ = static_cast<GridType>(tabWidget_->currentIndex());
        accept();
    }
}

bool GridDialog::validateInput() {
    int currentTab = tabWidget_->currentIndex();
    
    if (currentTab == 0) { // Uniform
        if (spinNX_->value() * spinNY_->value() * spinNZ_->value() > 1000000) {
            QMessageBox::warning(this, "Too Many Cells",
                "Total number of cells exceeds 1,000,000. Please reduce grid dimensions.");
            return false;
        }
        return true;
    } else if (currentTab == 1) { // Variable
        // TODO: Validate variable spacing tables
        return true;
    } else { // From file
        if (editFilePath_->text().isEmpty()) {
            QMessageBox::warning(this, "No File Selected",
                "Please select a grid file.");
            return false;
        }
        return true;
    }
}

int GridDialog::getNX() const { return spinNX_->value(); }
int GridDialog::getNY() const { return spinNY_->value(); }
int GridDialog::getNZ() const { return spinNZ_->value(); }
double GridDialog::getDX() const { return spinDX_->value(); }
double GridDialog::getDY() const { return spinDY_->value(); }
double GridDialog::getDZ() const { return spinDZ_->value(); }
double GridDialog::getOriginX() const { return spinOriginX_->value(); }
double GridDialog::getOriginY() const { return spinOriginY_->value(); }
double GridDialog::getOriginZ() const { return spinOriginZ_->value(); }

void GridDialog::onGenerateVariable() {
    // This is now handled by generateVariableSpacing()
    // which is called from the individual button handlers
}

void GridDialog::onImportSpacing() {
    QString fileName = QFileDialog::getOpenFileName(this, "Import Spacing",
        QString(), "Text Files (*.txt *.csv);;All Files (*.*)");
    
    if (!fileName.isEmpty()) {
        // TODO: Parse file and populate spacing tables
        QMessageBox::information(this, "Import Spacing",
            "Spacing import functionality coming soon!");
    }
}
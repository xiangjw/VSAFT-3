#include "InitialConditionPanel.h"
#include "InitialConditionTableDialog.h"
#include "ProjectManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QRegularExpression>
#include <QFrame>

InitialConditionPanel::InitialConditionPanel(QWidget* parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    
    setupUI();
    loadInitialConditions();
}

void InitialConditionPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    
    auto* infoLabel = new QLabel(
        "<b>Initial Conditions</b><br>"
        "<i>Set uniform initial values for all nodes.</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Single group for all initial conditions
    initialConditionGroup_ = new QGroupBox("Uniform Values", this);
    auto* gridLayout = new QGridLayout(initialConditionGroup_);
    gridLayout->setSpacing(3);
    gridLayout->setColumnStretch(1, 1);
    gridLayout->setColumnStretch(3, 1);
    
    // Row 0: Head and Flux
    auto* lblHead = new QLabel("Head:", this);
    gridLayout->addWidget(lblHead, 0, 0);
    spnConstantHead_ = new QDoubleSpinBox(this);
    spnConstantHead_->setRange(-1000, 10000);
    spnConstantHead_->setDecimals(2);
    spnConstantHead_->setValue(100.0);
    // REMOVE suffix
    gridLayout->addWidget(spnConstantHead_, 0, 1);
    
    auto* lblFlux = new QLabel("Flux:", this);
    gridLayout->addWidget(lblFlux, 0, 2);
    spnUniformFlux_ = new QDoubleSpinBox(this);
    spnUniformFlux_->setRange(-1.0, 1.0);
    spnUniformFlux_->setDecimals(6);
    spnUniformFlux_->setValue(0.0);
    // REMOVE suffix
    gridLayout->addWidget(spnUniformFlux_, 0, 3);
    
    // Row 1: Concentration and Solute Flux
    auto* lblConc = new QLabel("Conc:", this);
    gridLayout->addWidget(lblConc, 1, 0);
    spnConstantConc_ = new QDoubleSpinBox(this);
    spnConstantConc_->setRange(0, 100000);
    spnConstantConc_->setDecimals(2);
    spnConstantConc_->setValue(0.0);
    // REMOVE suffix
    gridLayout->addWidget(spnConstantConc_, 1, 1);
    
    auto* lblSoluteFlux = new QLabel("S.Flux:", this);
    gridLayout->addWidget(lblSoluteFlux, 1, 2);
    spnUniformSoluteFlux_ = new QDoubleSpinBox(this);
    spnUniformSoluteFlux_->setRange(-1000.0, 1000.0);
    spnUniformSoluteFlux_->setDecimals(6);
    spnUniformSoluteFlux_->setValue(0.0);
    // REMOVE suffix
    gridLayout->addWidget(spnUniformSoluteFlux_, 1, 3);
    
    // Row 2: Node count label (spans all columns)
    gridLayout->addWidget(new QLabel("Grid:", this), 2, 0);
    lblNodeCount_ = new QLabel("No grid", this);
    lblNodeCount_->setStyleSheet("QLabel { color: #666; font-style: italic; }");
    gridLayout->addWidget(lblNodeCount_, 2, 1, 1, 3);
    
    layout->addWidget(initialConditionGroup_);
    
    // Buttons - ALL IN ONE LINE (compact)
    auto* buttonLayout = new QHBoxLayout();
    
    btnApplyUniform_ = new QPushButton("Apply", this);
    btnEditHead_ = new QPushButton("Edit", this);
    btnEditHead_->setEnabled(false);
    btnImport_ = new QPushButton("Import", this);
    btnExport_ = new QPushButton("Export", this);
    
    buttonLayout->addWidget(btnApplyUniform_);
    buttonLayout->addWidget(btnEditHead_);
    buttonLayout->addWidget(btnImport_);
    buttonLayout->addWidget(btnExport_);
    buttonLayout->addStretch();
    
    layout->addLayout(buttonLayout);
    layout->addStretch();
    
    // Connect signals (same as before)
    connect(spnConstantHead_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &InitialConditionPanel::onUniformValueChanged);
    connect(spnUniformFlux_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &InitialConditionPanel::onUniformValueChanged);
    connect(spnConstantConc_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &InitialConditionPanel::onUniformValueChanged);
    connect(spnUniformSoluteFlux_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &InitialConditionPanel::onUniformValueChanged);
    
    connect(btnApplyUniform_, &QPushButton::clicked, this, &InitialConditionPanel::onApplyUniform);
    connect(btnEditHead_, &QPushButton::clicked, this, &InitialConditionPanel::onEditTable);
    connect(btnImport_, &QPushButton::clicked, this, &InitialConditionPanel::onImport);
    connect(btnExport_, &QPushButton::clicked, this, &InitialConditionPanel::onExport);
}

void InitialConditionPanel::loadInitialConditions() {
    auto& icData = Module::ProjectManager::instance().initialConditionData();
    auto& gridData = Module::ProjectManager::instance().gridData();

    isLoading_ = true;

    // Load uniform values
    spnConstantHead_->setValue(icData.uniformHead());
    spnConstantConc_->setValue(icData.uniformConcentration());
    spnUniformFlux_->setValue(0.0);
    spnUniformSoluteFlux_->setValue(0.0);

    // ✅ FIX: Check if grid is valid before showing node count
    if (gridData.grid() && gridData.isValid()) {
        int totalNodes = gridData.totalNodes();
        lblNodeCount_->setText(QString("%1 nodes").arg(totalNodes));
        lblNodeCount_->setStyleSheet("QLabel { color: #2a7fff; font-weight: bold; }");
        btnEditHead_->setEnabled(true);
    } else {
        lblNodeCount_->setText("No grid");
        lblNodeCount_->setStyleSheet("QLabel { color: #666; font-style: italic; }");
        btnEditHead_->setEnabled(false);
    }

    isLoading_ = false;
}

void InitialConditionPanel::saveInitialConditions() {
    if (isLoading_) return;

    auto& icData = Module::ProjectManager::instance().initialConditionData();

    icData.setUniformHead(spnConstantHead_->value());
    icData.setUniformConcentration(spnConstantConc_->value());

    emit signalInitialConditionsChanged();
}

void InitialConditionPanel::onUniformValueChanged() {
    saveInitialConditions();
}

void InitialConditionPanel::onApplyUniform() {
    auto& gridData = Module::ProjectManager::instance().gridData();

    if (!gridData.grid()) {
        QMessageBox::warning(this, "No Grid",
            "Please create a grid first.");
        return;
    }

    auto reply = QMessageBox::question(
        this,
        "Apply Uniform Values",
        QString("Apply uniform values to all %1 nodes?\n\n"
                "Head: %2 m\n"
                "Flux: %3 m/s\n"
                "Concentration: %4 mg/L\n"
                "Solute Flux: %5 mg/L/s\n\n"
                "This will overwrite all node-specific values.")
            .arg(gridData.totalNodes())
            .arg(spnConstantHead_->value(), 0, 'f', 2)
            .arg(spnUniformFlux_->value(), 0, 'e', 6)
            .arg(spnConstantConc_->value(), 0, 'f', 2)
            .arg(spnUniformSoluteFlux_->value(), 0, 'e', 6),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (reply != QMessageBox::Yes) return;

    auto& icData = Module::ProjectManager::instance().initialConditionData();

    // Clear all overrides
    icData.clearAllOverrides();

    // Update uniform values
    icData.setUniformHead(spnConstantHead_->value());
    icData.setUniformConcentration(spnConstantConc_->value());

    // Create uniform state with all values
    Model::State uniformState;
    uniformState.setHead(spnConstantHead_->value());
    uniformState.setFlux(spnUniformFlux_->value());
    uniformState.setConcentration(spnConstantConc_->value());
    uniformState.setSoluteFlux(spnUniformSoluteFlux_->value());
    uniformState.setStatus(Model::State::Status::Initial);

    // Apply to all nodes
    int totalNodes = gridData.totalNodes();
    for (int nodeId = 0; nodeId < totalNodes; ++nodeId) {
        icData.setNodeState(nodeId, uniformState);
    }

    emit signalInitialConditionsChanged();

    QMessageBox::information(this, "Applied",
        QString("Uniform initial conditions applied to all %1 nodes.")
            .arg(totalNodes));
}

void InitialConditionPanel::onEditTable() {
    auto& gridData = Module::ProjectManager::instance().gridData();

    if (!gridData.grid()) {
        QMessageBox::warning(this, "No Grid",
            "Please create a grid first.");
        return;
    }

    // Create and show dialog
    InitialConditionTableDialog dialog(this);

    if (dialog.exec() == QDialog::Accepted) {
        emit signalInitialConditionsChanged();
    }
}

void InitialConditionPanel::onImport() {
    QString filename = QFileDialog::getOpenFileName(
        this,
        "Import Initial Conditions",
        QString(),
        "Data Files (*.dat *.txt *.csv);;All Files (*.*)");

    if (filename.isEmpty()) return;

    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error",
            "Failed to open file:\n" + filename);
        return;
    }

    QTextStream in(&file);
    auto& icData = Module::ProjectManager::instance().initialConditionData();

    int importedCount = 0;
    int lineNum = 0;

    // Expected format: NodeID Head Flux Concentration SoluteFlux
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        lineNum++;

        if (line.isEmpty() || line.startsWith("#")) continue;

        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);

        if (parts.size() < 5) {
            QMessageBox::warning(this, "Import Warning",
                QString("Invalid format at line %1. Expected: NodeID Head Flux Concentration SoluteFlux").arg(lineNum));
            continue;
        }

        bool okId, okHead, okFlux, okConc, okSFlux;
        long nodeId = parts[0].toLong(&okId);
        double head = parts[1].toDouble(&okHead);
        double flux = parts[2].toDouble(&okFlux);
        double conc = parts[3].toDouble(&okConc);
        double sFlux = parts[4].toDouble(&okSFlux);

        if (!okId || !okHead || !okFlux || !okConc || !okSFlux) {
            QMessageBox::warning(this, "Import Warning",
                QString("Invalid data at line %1").arg(lineNum));
            continue;
        }

        Model::State state;
        state.setHead(head);
        state.setFlux(flux);
        state.setConcentration(conc);
        state.setSoluteFlux(sFlux);
        state.setStatus(Model::State::Status::Initial);

        icData.setNodeState(nodeId, state);
        importedCount++;
    }

    file.close();

    QMessageBox::information(this, "Import Complete",
        QString("Successfully imported initial conditions for %1 nodes from:\n%2")
        .arg(importedCount)
        .arg(filename));

    emit signalInitialConditionsChanged();
}

void InitialConditionPanel::onExport() {
    auto& gridData = Module::ProjectManager::instance().gridData();
    auto& icData = Module::ProjectManager::instance().initialConditionData();

    if (!gridData.grid()) {
        QMessageBox::warning(this, "No Grid",
            "Please create a grid first.");
        return;
    }

    QString filename = QFileDialog::getSaveFileName(
        this,
        "Export Initial Conditions",
        "initial_conditions.dat",
        "Data Files (*.dat *.txt);;All Files (*.*)");

    if (filename.isEmpty()) return;

    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error",
            "Failed to create file:\n" + filename);
        return;
    }

    QTextStream out(&file);

    // Write header
    out << "# Initial Conditions Export\n";
    out << "# Format: NodeID Head(m) Flux(m/s) Concentration(mg/L) SoluteFlux(mg/L/s)\n";
    out << "#\n";

    // Write all nodes
    int totalNodes = gridData.totalNodes();
    for (int nodeId = 0; nodeId < totalNodes; ++nodeId) {
        Model::State state = icData.getNodeState(nodeId);

        double head = state.head().value_or(icData.uniformHead());
        double flux = state.flux().value_or(0.0);
        double conc = state.concentration().value_or(icData.uniformConcentration());
        double sFlux = state.soluteFlux().value_or(0.0);

        out << nodeId << " "
            << QString::number(head, 'f', 6) << " "
            << QString::number(flux, 'e', 6) << " "
            << QString::number(conc, 'f', 6) << " "
            << QString::number(sFlux, 'e', 6) << "\n";
    }

    file.close();

    QMessageBox::information(this, "Export Complete",
        QString("Exported initial conditions for %1 nodes to:\n%2")
        .arg(totalNodes)
        .arg(filename));
}

// Add this new method to refresh the node count when grid changes
void InitialConditionPanel::onGridChanged() {
    loadInitialConditions();  // Reload to update node count
}
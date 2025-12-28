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
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(5);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // ========== Initial Conditions (All in One Group) ==========
    initialConditionGroup_ = new QGroupBox("Initial Conditions", this);
    auto* groupLayout = new QVBoxLayout(initialConditionGroup_);
    groupLayout->setSpacing(6);

    // Row 1: Head and Flux - using HBoxLayout
    auto* row1Layout = new QHBoxLayout();
    row1Layout->setSpacing(3);
    
    auto* lblHead = new QLabel("Head:", this);
    lblHead->setMinimumWidth(35);
    lblHead->setMaximumWidth(35);
    row1Layout->addWidget(lblHead);
    
    spnUniformHead_ = new QDoubleSpinBox(this);
    spnUniformHead_->setRange(-10000.0, 10000.0);
    spnUniformHead_->setValue(100.0);
    spnUniformHead_->setDecimals(3);
    spnUniformHead_->setFixedWidth(85);
    spnUniformHead_->setToolTip("Default initial head for all nodes (m)");
    row1Layout->addWidget(spnUniformHead_);
    
    row1Layout->addSpacing(10);
    
    auto* lblFlux = new QLabel("Flux:", this);
    lblFlux->setMinimumWidth(35);
    lblFlux->setMaximumWidth(35);
    row1Layout->addWidget(lblFlux);
    
    spnUniformFlux_ = new QDoubleSpinBox(this);
    spnUniformFlux_->setRange(-10000.0, 10000.0);
    spnUniformFlux_->setValue(0.0);
    spnUniformFlux_->setDecimals(6);
    spnUniformFlux_->setFixedWidth(85);
    spnUniformFlux_->setToolTip("Default initial flux for all nodes (m/s)");
    row1Layout->addWidget(spnUniformFlux_);
    
    row1Layout->addStretch();
    groupLayout->addLayout(row1Layout);
    
    // Row 2: Concentration and Solute Flux - using HBoxLayout
    auto* row2Layout = new QHBoxLayout();
    row2Layout->setSpacing(3);
    
    auto* lblConc = new QLabel("Conc:", this);
    lblConc->setMinimumWidth(35);
    lblConc->setMaximumWidth(35);
    row2Layout->addWidget(lblConc);
    
    spnUniformConcentration_ = new QDoubleSpinBox(this);
    spnUniformConcentration_->setRange(0.0, 100000.0);
    spnUniformConcentration_->setValue(0.0);
    spnUniformConcentration_->setDecimals(6);
    spnUniformConcentration_->setFixedWidth(85);
    spnUniformConcentration_->setToolTip("Default initial concentration for all nodes (mg/L)");
    row2Layout->addWidget(spnUniformConcentration_);
    
    row2Layout->addSpacing(10);
    
    auto* lblSFlux = new QLabel("S.Flx:", this);
    lblSFlux->setMinimumWidth(35);
    lblSFlux->setMaximumWidth(35);
    row2Layout->addWidget(lblSFlux);
    
    spnUniformSoluteFlux_ = new QDoubleSpinBox(this);
    spnUniformSoluteFlux_->setRange(-10000.0, 10000.0);
    spnUniformSoluteFlux_->setValue(0.0);
    spnUniformSoluteFlux_->setDecimals(6);
    spnUniformSoluteFlux_->setFixedWidth(85);
    spnUniformSoluteFlux_->setToolTip("Default initial solute flux for all nodes (mg/L/s)");
    row2Layout->addWidget(spnUniformSoluteFlux_);
    
    row2Layout->addStretch();
    groupLayout->addLayout(row2Layout);

    // Apply button layout
    auto* applyLayout = new QHBoxLayout();
    btnApplyUniform_ = new QPushButton("Apply to All", this);
    btnApplyUniform_->setToolTip("Apply uniform initial conditions to all nodes");
    btnApplyUniform_->setMinimumWidth(90);
    btnApplyUniform_->setMinimumHeight(28);
    applyLayout->addWidget(btnApplyUniform_);
    applyLayout->addStretch();
    groupLayout->addLayout(applyLayout);

    // Separator line
    auto* separator = new QFrame(this);
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    groupLayout->addWidget(separator);

    // Node count label
    lblNodeCount_ = new QLabel("No grid", this);
    lblNodeCount_->setStyleSheet("QLabel { color: #666; font-style: italic; }");
    lblNodeCount_->setAlignment(Qt::AlignCenter);
    QFont smallFont = lblNodeCount_->font();
    smallFont.setPointSize(8);
    lblNodeCount_->setFont(smallFont);
    groupLayout->addWidget(lblNodeCount_);

    // Edit table button
    auto* tableLayout = new QHBoxLayout();
    btnEditTable_ = new QPushButton("Edit Table...", this);
    btnEditTable_->setToolTip("Open dialog to view and edit initial conditions for all nodes");
    btnEditTable_->setMinimumWidth(90);
    btnEditTable_->setMinimumHeight(28);
    btnEditTable_->setEnabled(false);
    tableLayout->addWidget(btnEditTable_);
    tableLayout->addStretch();
    groupLayout->addLayout(tableLayout);

    // Import/Export buttons
    auto* importExportLayout = new QHBoxLayout();
    
    btnImport_ = new QPushButton("Import", this);
    btnImport_->setToolTip("Import initial conditions from file");
    btnImport_->setMinimumWidth(60);
    btnImport_->setMinimumHeight(26);
    importExportLayout->addWidget(btnImport_);

    btnExport_ = new QPushButton("Export", this);
    btnExport_->setToolTip("Export initial conditions to file");
    btnExport_->setMinimumWidth(60);
    btnExport_->setMinimumHeight(26);
    importExportLayout->addWidget(btnExport_);
    
    importExportLayout->addStretch();
    groupLayout->addLayout(importExportLayout);

    mainLayout->addWidget(initialConditionGroup_);
    mainLayout->addStretch();

    // Connect signals
    connect(spnUniformHead_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &InitialConditionPanel::onUniformValueChanged);
    connect(spnUniformFlux_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &InitialConditionPanel::onUniformValueChanged);
    connect(spnUniformConcentration_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &InitialConditionPanel::onUniformValueChanged);
    connect(spnUniformSoluteFlux_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &InitialConditionPanel::onUniformValueChanged);
    connect(btnApplyUniform_, &QPushButton::clicked, this, &InitialConditionPanel::onApplyUniform);
    connect(btnEditTable_, &QPushButton::clicked, this, &InitialConditionPanel::onEditTable);
    connect(btnImport_, &QPushButton::clicked, this, &InitialConditionPanel::onImport);
    connect(btnExport_, &QPushButton::clicked, this, &InitialConditionPanel::onExport);
}

void InitialConditionPanel::loadInitialConditions() {
    auto& icData = Module::ProjectManager::instance().initialConditionData();
    auto& gridData = Module::ProjectManager::instance().gridData();

    isLoading_ = true;

    // Load uniform values
    spnUniformHead_->setValue(icData.uniformHead());
    spnUniformConcentration_->setValue(icData.uniformConcentration());

    // Set flux values to 0 for now
    spnUniformFlux_->setValue(0.0);
    spnUniformSoluteFlux_->setValue(0.0);

    // Update node count label
    if (gridData.grid()) {
        int totalNodes = gridData.totalNodes();
        lblNodeCount_->setText(QString("%1 nodes").arg(totalNodes));
        lblNodeCount_->setStyleSheet("QLabel { color: #2a7fff; font-weight: bold; }");
        btnEditTable_->setEnabled(true);
    } else {
        lblNodeCount_->setText("No grid");
        lblNodeCount_->setStyleSheet("QLabel { color: #666; font-style: italic; }");
        btnEditTable_->setEnabled(false);
    }

    isLoading_ = false;
}

void InitialConditionPanel::saveInitialConditions() {
    if (isLoading_) return;

    auto& icData = Module::ProjectManager::instance().initialConditionData();

    icData.setUniformHead(spnUniformHead_->value());
    icData.setUniformConcentration(spnUniformConcentration_->value());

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
                "Head: %2\n"
                "Flux: %3\n"
                "Concentration: %4\n"
                "Solute Flux: %5\n\n"
                "This will overwrite all node-specific values.")
            .arg(gridData.totalNodes())
            .arg(spnUniformHead_->value(), 0, 'f', 3)
            .arg(spnUniformFlux_->value(), 0, 'e', 6)
            .arg(spnUniformConcentration_->value(), 0, 'f', 6)
            .arg(spnUniformSoluteFlux_->value(), 0, 'e', 6),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (reply != QMessageBox::Yes) return;

    auto& icData = Module::ProjectManager::instance().initialConditionData();

    // Clear all overrides
    icData.clearAllOverrides();

    // Update uniform values
    icData.setUniformHead(spnUniformHead_->value());
    icData.setUniformConcentration(spnUniformConcentration_->value());

    // Create uniform state with all values
    Model::State uniformState;
    uniformState.setHead(spnUniformHead_->value());
    uniformState.setFlux(spnUniformFlux_->value());
    uniformState.setConcentration(spnUniformConcentration_->value());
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
        // Save table data
        dialog.saveTable();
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
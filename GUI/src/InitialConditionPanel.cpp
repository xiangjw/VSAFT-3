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

InitialConditionPanel::InitialConditionPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    loadInitialConditions();
}

void InitialConditionPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ========== Initial Conditions (All in One Group) ==========
    initialConditionGroup_ = new QGroupBox("Initial Conditions", this);
    auto* groupLayout = new QVBoxLayout(initialConditionGroup_);
    groupLayout->setSpacing(10);

    // Uniform values form
    auto* uniformLayout = new QFormLayout();
    uniformLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    spnUniformHead_ = new QDoubleSpinBox(this);
    spnUniformHead_->setRange(-10000.0, 10000.0);
    spnUniformHead_->setValue(100.0);
    spnUniformHead_->setDecimals(3);
    spnUniformHead_->setToolTip("Default initial head for all nodes (m)");
    uniformLayout->addRow("Initial Head:", spnUniformHead_);

    spnUniformFlux_ = new QDoubleSpinBox(this);
    spnUniformFlux_->setRange(-10000.0, 10000.0);
    spnUniformFlux_->setValue(0.0);
    spnUniformFlux_->setDecimals(6);
    spnUniformFlux_->setToolTip("Default initial flux for all nodes (m/s)");
    uniformLayout->addRow("Initial Flux:", spnUniformFlux_);

    spnUniformConcentration_ = new QDoubleSpinBox(this);
    spnUniformConcentration_->setRange(0.0, 100000.0);
    spnUniformConcentration_->setValue(0.0);
    spnUniformConcentration_->setDecimals(6);
    spnUniformConcentration_->setToolTip("Default initial concentration for all nodes (mg/L)");
    uniformLayout->addRow("Initial Concentration:", spnUniformConcentration_);

    spnUniformSoluteFlux_ = new QDoubleSpinBox(this);
    spnUniformSoluteFlux_->setRange(-10000.0, 10000.0);
    spnUniformSoluteFlux_->setValue(0.0);
    spnUniformSoluteFlux_->setDecimals(6);
    spnUniformSoluteFlux_->setToolTip("Default initial solute flux for all nodes (mg/L/s)");
    uniformLayout->addRow("Initial Solute Flux:", spnUniformSoluteFlux_);

    groupLayout->addLayout(uniformLayout);

    // Apply to all button
    btnApplyUniform_ = new QPushButton("Apply to All Nodes", this);
    btnApplyUniform_->setToolTip("Apply uniform initial conditions to all nodes");
    btnApplyUniform_->setMinimumHeight(32);
    groupLayout->addWidget(btnApplyUniform_);

    // Separator line
    auto* separator = new QFrame(this);
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    groupLayout->addWidget(separator);

    // Node count label
    lblNodeCount_ = new QLabel("No grid loaded", this);
    lblNodeCount_->setStyleSheet("QLabel { color: #666; font-style: italic; padding: 5px; }");
    lblNodeCount_->setAlignment(Qt::AlignCenter);
    groupLayout->addWidget(lblNodeCount_);

    // Edit table button
    btnEditTable_ = new QPushButton("Edit Table...", this);
    btnEditTable_->setToolTip("Open dialog to view and edit initial conditions for all nodes");
    btnEditTable_->setMinimumHeight(32);
    btnEditTable_->setEnabled(false);
    groupLayout->addWidget(btnEditTable_);

    // Import/Export buttons
    auto* importExportLayout = new QHBoxLayout();
    
    btnImport_ = new QPushButton("Import...", this);
    btnImport_->setToolTip("Import initial conditions from a text file (NodeID Head Flux Concentration SoluteFlux)");
    importExportLayout->addWidget(btnImport_);

    btnExport_ = new QPushButton("Export...", this);
    btnExport_->setToolTip("Export current initial conditions to a text file");
    importExportLayout->addWidget(btnExport_);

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
        lblNodeCount_->setText(QString("%1 nodes in grid").arg(totalNodes));
        lblNodeCount_->setStyleSheet("QLabel { color: #2a7fff; font-weight: bold; padding: 5px; }");
        btnEditTable_->setEnabled(true);
    } else {
        lblNodeCount_->setText("No grid loaded");
        lblNodeCount_->setStyleSheet("QLabel { color: #666; font-style: italic; padding: 5px; }");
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
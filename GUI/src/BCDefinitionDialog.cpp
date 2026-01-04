#include "BCDefinitionDialog.h"
#include "ProjectManager.h"
#include "Types.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QHeaderView>
#include <QColorDialog>
#include <QMessageBox>
#include <QPalette>

BCDefinitionDialog::BCDefinitionDialog(int bcId, QWidget* parent)
    : QDialog(parent)
    , bcId_(bcId)
    , selectedColor_(128, 128, 128)
{
    setWindowTitle(bcId < 0 ? "Add Boundary Condition" : "Edit Boundary Condition");
    setModal(true);
    resize(500, 600);

    setupUI();
    loadBCData();
}

void BCDefinitionDialog::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);

    // Basic properties
    auto* basicGroup = new QGroupBox("Basic Properties", this);
    auto* basicLayout = new QFormLayout(basicGroup);

    nameEdit_ = new QLineEdit(this);
    basicLayout->addRow("Name:", nameEdit_);

    // ✅ Type and Color on ONE LINE
    auto* typeColorLayout = new QHBoxLayout();
    
    typeCombo_ = new QComboBox(this);
    typeCombo_->setMinimumWidth(150);
    // ✅ Filter BC types based on simulation type
    auto& settings = Module::ProjectManager::instance().modelSettings();
    bool hasTransport = settings.hasTransport();
    
    // Always add flow-only types
    typeCombo_->addItem("Head", static_cast<int>(Model::BCType::Head));
    typeCombo_->addItem("Flux", static_cast<int>(Model::BCType::Flux));
    
    // ✅ Only add transport types if simulation has transport
    if (hasTransport) {
        typeCombo_->addItem("Conc.", static_cast<int>(Model::BCType::Concentration));
        typeCombo_->addItem("Conc. Flux", static_cast<int>(Model::BCType::ConcFlux));
        typeCombo_->addItem("Head/Conc.", static_cast<int>(Model::BCType::HeadConc));
        typeCombo_->addItem("Flux/Conc.", static_cast<int>(Model::BCType::FluxConc));
    }
    
    connect(typeCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BCDefinitionDialog::onBCTypeChanged);
    
    typeColorLayout->addWidget(typeCombo_);
    typeColorLayout->addStretch();  
    
    // Add "Color:" label
    auto* colorLabel = new QLabel("Color:", this);
    typeColorLayout->addWidget(colorLabel);
    
    colorButton_ = new QPushButton(this);
    colorButton_->setMinimumWidth(150);

    /* colorButton_->setText("Color");
    colorButton_->setStyleSheet(
        "QPushButton { "
        "  text-align: left; "
        "  padding-left: 5px; "
        "  border: 1px solid #999; "
        "}"
    );*/
    connect(colorButton_, &QPushButton::clicked, this, &BCDefinitionDialog::onColorButtonClicked);
    
    
    typeColorLayout->addWidget(colorButton_);
    
    
    basicLayout->addRow("Type:", typeColorLayout);

    mainLayout->addWidget(basicGroup);

    // Flow BC group
    flowGroup_ = new QGroupBox("Flow BC (Head/Flux)", this);
    auto* flowLayout = new QVBoxLayout(flowGroup_);

    flowActiveCheck_ = new QCheckBox("Active", this);
    flowActiveCheck_->setChecked(true);
    connect(flowActiveCheck_, &QCheckBox::stateChanged,
            this, &BCDefinitionDialog::onFlowActiveChanged);
    flowLayout->addWidget(flowActiveCheck_);

    flowTimeTable_ = new QTableWidget(this);
    flowTimeTable_->setColumnCount(2);
    flowTimeTable_->setHorizontalHeaderLabels({"Time", "Value"});
    flowTimeTable_->horizontalHeader()->setStretchLastSection(true);
    flowLayout->addWidget(flowTimeTable_);

    auto* flowButtonLayout = new QHBoxLayout();
    addFlowTimeButton_ = new QPushButton("Add Time", this);
    deleteFlowTimeButton_ = new QPushButton("Delete", this);
    connect(addFlowTimeButton_, &QPushButton::clicked, this, &BCDefinitionDialog::onAddTimeValueClicked);
    connect(deleteFlowTimeButton_, &QPushButton::clicked, this, &BCDefinitionDialog::onDeleteTimeValueClicked);
    flowButtonLayout->addWidget(addFlowTimeButton_);
    flowButtonLayout->addWidget(deleteFlowTimeButton_);
    flowButtonLayout->addStretch();
    flowLayout->addLayout(flowButtonLayout);

    mainLayout->addWidget(flowGroup_);

    // Transport BC group
    transportGroup_ = new QGroupBox("Transport BC (Conc./Conc. Flux)", this);
    auto* transportLayout = new QVBoxLayout(transportGroup_);

    transportActiveCheck_ = new QCheckBox("Active", this);
    connect(transportActiveCheck_, &QCheckBox::stateChanged,
            this, &BCDefinitionDialog::onTransportActiveChanged);
    transportLayout->addWidget(transportActiveCheck_);

    transportTimeTable_ = new QTableWidget(this);
    transportTimeTable_->setColumnCount(2);
    transportTimeTable_->setHorizontalHeaderLabels({"Time", "Value"});
    transportTimeTable_->horizontalHeader()->setStretchLastSection(true);
    transportLayout->addWidget(transportTimeTable_);

    auto* transportButtonLayout = new QHBoxLayout();
    addTransportTimeButton_ = new QPushButton("Add Time", this);
    deleteTransportTimeButton_ = new QPushButton("Delete", this);
    connect(addTransportTimeButton_, &QPushButton::clicked, this, &BCDefinitionDialog::onAddTimeValueClicked);
    connect(deleteTransportTimeButton_, &QPushButton::clicked, this, &BCDefinitionDialog::onDeleteTimeValueClicked);
    transportButtonLayout->addWidget(addTransportTimeButton_);
    transportButtonLayout->addWidget(deleteTransportTimeButton_);
    transportButtonLayout->addStretch();
    transportLayout->addLayout(transportButtonLayout);

    mainLayout->addWidget(transportGroup_);

    // Dialog buttons
    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    okButton_ = new QPushButton("OK", this);
    cancelButton_ = new QPushButton("Cancel", this);
    
    connect(okButton_, &QPushButton::clicked, this, &BCDefinitionDialog::onAccepted);
    connect(cancelButton_, &QPushButton::clicked, this, &QDialog::reject);
    
    buttonLayout->addWidget(okButton_);
    buttonLayout->addWidget(cancelButton_);
    
    mainLayout->addLayout(buttonLayout);
}

void BCDefinitionDialog::loadBCData() {
    auto& pm = Module::ProjectManager::instance();

    if (bcId_ < 0) {
        // New BC - generate name
        std::string bcName = pm.bcData().generateNextBCName();
        nameEdit_->setText(QString::fromStdString(bcName));
        
        // ✅ Use distinct color
        int bcCount = pm.bcData().bcCount();
        selectedColor_ = ColorUtils::getDistinctColor(bcCount);
        
        // Default: Head type with value 100.0 at time 0
        currentBC_ = Model::BoundaryCondition(bcName, Model::BCType::Head);
        currentBC_.getFlowBC().setConstantValue(100.0);
        
    } else {
        // Edit existing BC
        const auto* bc = pm.bcData().getBC(bcId_);
        if (!bc) {
            QMessageBox::critical(this, "Error", "BC not found!");
            reject();
            return;
        }
        
        currentBC_ = *bc;
        nameEdit_->setText(QString::fromStdString(bc->getName()));
        
        unsigned char r, g, b;
        bc->getColor(r, g, b);
        selectedColor_ = QColor(r, g, b);
        
        // ✅ Set type combo (might not exist if switching simulation types)
        int typeIndex = typeCombo_->findData(static_cast<int>(bc->getType()));
        if (typeIndex >= 0) {
            typeCombo_->setCurrentIndex(typeIndex);
        } else {
            // BC type not available in current simulation type - default to Head
            typeCombo_->setCurrentIndex(0);
            QMessageBox::warning(this, "BC Type Changed",
                "The original BC type is not available in the current simulation type.\n"
                "Defaulting to Head type.");
        }
    }

    updateColorButton();
    populateTimeValueTable(currentBC_.getFlowBC(), flowTimeTable_);
    populateTimeValueTable(currentBC_.getTransportBC(), transportTimeTable_);

    flowActiveCheck_->setChecked(currentBC_.getFlowBC().active);
    transportActiveCheck_->setChecked(currentBC_.getTransportBC().active);

    updateUIForBCType();
}

void BCDefinitionDialog::updateUIForBCType() {
    auto bcType = static_cast<Model::BCType>(typeCombo_->currentData().toInt());
    
    // ✅ Show/hide groups based on BC type
    switch (bcType) {
        case Model::BCType::Head:
        case Model::BCType::Flux:
            flowGroup_->setVisible(true);
            transportGroup_->setVisible(false);
            flowGroup_->setTitle(bcType == Model::BCType::Head ? "Head Values" : "Flux Values");
            break;
            
        case Model::BCType::Concentration:
        case Model::BCType::ConcFlux:
            flowGroup_->setVisible(false);
            transportGroup_->setVisible(true);
            transportGroup_->setTitle(bcType == Model::BCType::Concentration ? 
                                     "Concentration Values" : "Concentration Flux Values");
            break;
            
        case Model::BCType::HeadConc:
        case Model::BCType::FluxConc:
            // ✅ SHOW BOTH for combined types (types 4 and 5)
            flowGroup_->setVisible(true);
            transportGroup_->setVisible(true);
            flowGroup_->setTitle(bcType == Model::BCType::HeadConc ? "Head Values" : "Flux Values");
            transportGroup_->setTitle("Concentration Values");
            break;
    }
    
    // ✅ Adjust dialog size based on visible groups
    if (flowGroup_->isVisible() && transportGroup_->isVisible()) {
        resize(500, 750);  // Both visible - taller
    } else {
        resize(500, 500);  // Only one visible - shorter
    }
}

void BCDefinitionDialog::updateColorButton() {
    QString colorStyle = QString(
        "QPushButton { "
        "  background-color: rgb(%1, %2, %3); "
        "  color: %4; "
        "  text-align: left; "
        "  padding-left: 5px; "
        "  border: 1px solid #999; "
        "  font-weight: bold; "
        "}"
    ).arg(selectedColor_.red())
     .arg(selectedColor_.green())
     .arg(selectedColor_.blue())
     .arg(selectedColor_.lightness() > 128 ? "black" : "white");
    
    colorButton_->setStyleSheet(colorStyle);
}

void BCDefinitionDialog::populateTimeValueTable(const Model::BCDefinition& bcDef, QTableWidget* table) {
    table->setRowCount(static_cast<int>(bcDef.values.size()));
    
    int row = 0;
    for (const auto& [time, value] : bcDef.values) {
        auto* timeItem = new QTableWidgetItem(QString::number(time));
        auto* valueItem = new QTableWidgetItem(QString::number(value));
        table->setItem(row, 0, timeItem);
        table->setItem(row, 1, valueItem);
        ++row;
    }
}

void BCDefinitionDialog::extractTimeValues(QTableWidget* table, Model::BCDefinition& bcDef) {
    bcDef.values.clear();
    
    for (int row = 0; row < table->rowCount(); ++row) {
        double time = table->item(row, 0)->text().toDouble();
        double value = table->item(row, 1)->text().toDouble();
        bcDef.values[time] = value;
    }
}

void BCDefinitionDialog::onBCTypeChanged(int index) {
    Q_UNUSED(index);
    updateUIForBCType();
}

void BCDefinitionDialog::onFlowActiveChanged(int state) {
    bool active = (state == Qt::Checked);
    flowTimeTable_->setEnabled(active);
    addFlowTimeButton_->setEnabled(active);
    deleteFlowTimeButton_->setEnabled(active);
}

void BCDefinitionDialog::onTransportActiveChanged(int state) {
    bool active = (state == Qt::Checked);
    transportTimeTable_->setEnabled(active);
    addTransportTimeButton_->setEnabled(active);
    deleteTransportTimeButton_->setEnabled(active);
}

void BCDefinitionDialog::onAddTimeValueClicked() {
    QTableWidget* table = (sender() == addFlowTimeButton_) ? flowTimeTable_ : transportTimeTable_;
    
    int row = table->rowCount();
    table->insertRow(row);
    
    table->setItem(row, 0, new QTableWidgetItem("0.0"));
    table->setItem(row, 1, new QTableWidgetItem("0.0"));
}

void BCDefinitionDialog::onDeleteTimeValueClicked() {
    QTableWidget* table = (sender() == deleteFlowTimeButton_) ? flowTimeTable_ : transportTimeTable_;
    
    auto selectedItems = table->selectedItems();
    if (selectedItems.isEmpty()) {
        return;
    }
    
    int row = selectedItems.first()->row();
    table->removeRow(row);
}

void BCDefinitionDialog::onColorButtonClicked() {
    QColor color = QColorDialog::getColor(selectedColor_, this, "Choose BC Color");
    if (color.isValid()) {
        selectedColor_ = color;
        updateColorButton();
    }
}

void BCDefinitionDialog::onAccepted() {
    // Validate name
    QString name = nameEdit_->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "BC name cannot be empty.");
        return;
    }

    // Create BC object
    Model::BoundaryCondition bc(name.toStdString(),
                                static_cast<Model::BCType>(typeCombo_->currentData().toInt()));
    
    bc.setColor(selectedColor_.red(), selectedColor_.green(), selectedColor_.blue());

    // Extract flow BC
    bc.getFlowBC().active = flowActiveCheck_->isChecked();
    extractTimeValues(flowTimeTable_, bc.getFlowBC());

    // Extract transport BC
    bc.getTransportBC().active = transportActiveCheck_->isChecked();
    extractTimeValues(transportTimeTable_, bc.getTransportBC());

    // Validate
    if (!bc.isValid()) {
        QMessageBox::warning(this, "Validation Error",
                           QString::fromStdString(bc.getValidationMessage()));
        return;
    }

    // Save to ProjectManager
    auto& pm = Module::ProjectManager::instance();
    
    if (bcId_ < 0) {
        // Add new BC
        int newId = pm.addBC(bc);
        if (newId < 0) {
            QMessageBox::critical(this, "Error", "Failed to add BC.");
            return;
        }
    } else {
        // Update existing BC
        if (!pm.updateBC(bcId_, bc)) {
            QMessageBox::critical(this, "Error", "Failed to update BC.");
            return;
        }
    }

    accept();
}
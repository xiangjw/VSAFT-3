#include "MaterialPropertiesDialog.h"
#include <QTabWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QHeaderView>
#include <QColorDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QDoubleValidator>
#include <QIntValidator>

// Use Model namespace utilities
using namespace Model;

// ========== Helper: Convert Model types to QString ==========
namespace {
    QString toQString(const std::string& str) {
        return QString::fromStdString(str);
    }

    std::string toStdString(const QString& str) {
        return str.toStdString();
    }
}

// ========== MaterialPropertiesDialog ==========

MaterialPropertiesDialog::MaterialPropertiesDialog(MaterialDefinition& material, 
                                                   bool includeSoluteTransport,
                                                   QWidget* parent)
    : QDialog(parent), material_(material) {
    setWindowTitle("Material Properties");
    setMinimumSize(1000, 700);
    
    // Copy properties from material to dialog's property map
    properties_ = material_.properties();
    
    setupUI(includeSoluteTransport);
    loadMaterialData();
}

void MaterialPropertiesDialog::setupUI(bool includeSoluteTransport) {
    auto* mainLayout = new QVBoxLayout(this);
    
    // ========== Basic Info Group ==========
    auto* basicGroup = new QGroupBox("Basic Information", this);
    auto* basicLayout = new QFormLayout(basicGroup);
    
    edtName_ = new QLineEdit(this);
    basicLayout->addRow("Name:", edtName_);
    
    auto* colorLayout = new QHBoxLayout();
    btnColor_ = new QPushButton("Select Color", this);
    connect(btnColor_, &QPushButton::clicked, this, [this]() {
        QColor color = material_.color();
        QColor newColor = QColorDialog::getColor(color, this, "Select Material Color");
        if (newColor.isValid()) {
            material_.setColor(newColor);
            QString style = QString("background-color: %1; color: %2;")
                .arg(newColor.name())
                .arg(newColor.lightness() > 128 ? "black" : "white");
            btnColor_->setStyleSheet(style);
            btnColor_->setText(newColor.name());
        }
    });
    colorLayout->addWidget(btnColor_);
    colorLayout->addStretch();
    basicLayout->addRow("Color:", colorLayout);
    
    chkHomogeneous_ = new QCheckBox("Homogeneous Material", this);
    basicLayout->addRow("", chkHomogeneous_);
    
    cmbConstitutive_ = new QComboBox(this);
    cmbConstitutive_->addItems({
        toQString(constitutiveModelToString(ConstitutiveModel::VanGenuchten)),
        toQString(constitutiveModelToString(ConstitutiveModel::BrooksCorey)),
        toQString(constitutiveModelToString(ConstitutiveModel::Gardner))
    });
    basicLayout->addRow("Constitutive Model:", cmbConstitutive_);
    
    mainLayout->addWidget(basicGroup);
    
    // ========== Properties Tabs ==========
    tabWidget_ = new QTabWidget(this);
    
    setupGeneralTab();
    setupUnsaturatedTab();
    if (includeSoluteTransport) {
        setupSoluteTab();
    }
    
    mainLayout->addWidget(tabWidget_, 1);
    
    // ========== Buttons ==========
    auto* buttonLayout = new QHBoxLayout();
    
    btnImport_ = new QPushButton("Import...", this);
    btnExport_ = new QPushButton("Export...", this);
    
    buttonBox_ = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    
    buttonLayout->addWidget(btnImport_);
    buttonLayout->addWidget(btnExport_);
    buttonLayout->addStretch();
    buttonLayout->addWidget(buttonBox_);
    
    mainLayout->addLayout(buttonLayout);
    
    // ========== Connections ==========
    connect(buttonBox_, &QDialogButtonBox::accepted, this, &MaterialPropertiesDialog::onAccept);
    connect(buttonBox_, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(btnImport_, &QPushButton::clicked, this, &MaterialPropertiesDialog::onImport);
    connect(btnExport_, &QPushButton::clicked, this, &MaterialPropertiesDialog::onExport);
}

void MaterialPropertiesDialog::setupGeneralTab() {
    auto* generalWidget = new QWidget(this);
    auto* layout = new QVBoxLayout(generalWidget);
    
    tblGeneral_ = new QTableWidget(this);
    tblGeneral_->setColumnCount(3);
    tblGeneral_->setHorizontalHeaderLabels({"Property", "Value", "Random"});
    tblGeneral_->horizontalHeader()->setStretchLastSection(true);
    tblGeneral_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tblGeneral_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tblGeneral_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    tblGeneral_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblGeneral_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    
    connect(tblGeneral_, &QTableWidget::cellDoubleClicked,
            this, &MaterialPropertiesDialog::onPropertyCellDoubleClicked);
    
    auto* infoLabel = new QLabel("Double-click a row to edit property values", this);
    infoLabel->setStyleSheet("color: gray; font-style: italic;");
    
    layout->addWidget(infoLabel);
    layout->addWidget(tblGeneral_);
    tabWidget_->addTab(generalWidget, "General");
    
    // Populate with general properties
    QList<HydroProperty> generalProps = {
        HydroProperty::Kx, HydroProperty::Ky, HydroProperty::Kz,
        HydroProperty::Porosity, HydroProperty::SpecificStorage
    };
    updatePropertyTable(tblGeneral_, generalProps);
}

void MaterialPropertiesDialog::setupUnsaturatedTab() {
    auto* unsatWidget = new QWidget(this);
    auto* layout = new QVBoxLayout(unsatWidget);
    
    tblUnsaturated_ = new QTableWidget(this);
    tblUnsaturated_->setColumnCount(3);
    tblUnsaturated_->setHorizontalHeaderLabels({"Property", "Value", "Random"});
    tblUnsaturated_->horizontalHeader()->setStretchLastSection(true);
    tblUnsaturated_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tblUnsaturated_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tblUnsaturated_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    tblUnsaturated_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblUnsaturated_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    
    connect(tblUnsaturated_, &QTableWidget::cellDoubleClicked,
            this, &MaterialPropertiesDialog::onPropertyCellDoubleClicked);
    
    auto* infoLabel = new QLabel("Double-click a row to edit property values", this);
    infoLabel->setStyleSheet("color: gray; font-style: italic;");
    
    layout->addWidget(infoLabel);
    layout->addWidget(tblUnsaturated_);
    tabWidget_->addTab(unsatWidget, "Unsaturated");
    
    // Populate with unsaturated properties
    QList<HydroProperty> unsatProps = {
        HydroProperty::AlphaX, HydroProperty::AlphaY, HydroProperty::AlphaZ,
        HydroProperty::N, HydroProperty::ResidualContent
    };
    updatePropertyTable(tblUnsaturated_, unsatProps);
}

void MaterialPropertiesDialog::setupSoluteTab() {
    auto* soluteWidget = new QWidget(this);
    auto* layout = new QVBoxLayout(soluteWidget);
    
    tblSolute_ = new QTableWidget(this);
    tblSolute_->setColumnCount(3);
    tblSolute_->setHorizontalHeaderLabels({"Property", "Value", "Random"});
    tblSolute_->horizontalHeader()->setStretchLastSection(true);
    tblSolute_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tblSolute_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tblSolute_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    tblSolute_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblSolute_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    
    connect(tblSolute_, &QTableWidget::cellDoubleClicked,
            this, &MaterialPropertiesDialog::onPropertyCellDoubleClicked);
    
    auto* infoLabel = new QLabel("Double-click a row to edit property values", this);
    infoLabel->setStyleSheet("color: gray; font-style: italic;");
    
    layout->addWidget(infoLabel);
    layout->addWidget(tblSolute_);
    tabWidget_->addTab(soluteWidget, "Solute Transport");
    
    // Populate with solute properties
    QList<HydroProperty> soluteProps = {
        HydroProperty::Longitudinal, HydroProperty::Transverse,
        HydroProperty::Diffusion, HydroProperty::BulkDensity,
        HydroProperty::DistributionCoef
    };
    updatePropertyTable(tblSolute_, soluteProps);
}

void MaterialPropertiesDialog::updatePropertyTable(QTableWidget* table, 
                                                   const QList<HydroProperty>& properties) {
    table->setRowCount(properties.size());
    
    for (int i = 0; i < properties.size(); ++i) {
        HydroProperty prop = properties[i];
        const RandomValue& rv = properties_[prop];
        
        // Property name - use Model utility function
        auto* nameItem = new QTableWidgetItem(toQString(hydroPropertyToString(prop)));
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        nameItem->setData(Qt::UserRole, static_cast<int>(prop));
        table->setItem(i, 0, nameItem);
        
        // Value
        auto* valueItem = new QTableWidgetItem(QString::number(rv.mean, 'g', 6));
        valueItem->setFlags(valueItem->flags() & ~Qt::ItemIsEditable);
        table->setItem(i, 1, valueItem);
        
        // Random indicator
        auto* randomItem = new QTableWidgetItem(rv.isRandom ? "Yes" : "No");
        randomItem->setFlags(randomItem->flags() & ~Qt::ItemIsEditable);
        if (rv.isRandom) {
            randomItem->setForeground(QBrush(QColor(0, 100, 200)));
            randomItem->setFont(QFont("Arial", 9, QFont::Bold));
        }
        table->setItem(i, 2, randomItem);
    }
    
    table->resizeColumnsToContents();
}

void MaterialPropertiesDialog::loadMaterialData() {
    edtName_->setText(toQString(material_.name()));
    chkHomogeneous_->setChecked(material_.isHomogeneous());
    cmbConstitutive_->setCurrentIndex(static_cast<int>(material_.constitutiveModel()));
    
    // Fixed: QColor doesn't use subscript operator
    QColor color = material_.color();
    QString colorStyle = QString("background-color: %1; color: %2;")
        .arg(color.name())
        .arg(color.lightness() > 128 ? "black" : "white");
    btnColor_->setStyleSheet(colorStyle);
    btnColor_->setText(color.name());
}

void MaterialPropertiesDialog::saveMaterialData() {
    material_.setName(toStdString(edtName_->text()));
    material_.setHomogeneous(chkHomogeneous_->isChecked());
    material_.setConstitutiveModel(static_cast<ConstitutiveModel>(cmbConstitutive_->currentIndex()));
    
    // Update material properties from dialog's property map
    material_.setProperties(properties_);
}

void MaterialPropertiesDialog::onPropertyCellDoubleClicked(int row, int column) {
    Q_UNUSED(column);
    
    QTableWidget* currentTable = qobject_cast<QTableWidget*>(
        tabWidget_->currentWidget()->findChild<QTableWidget*>());
    if (!currentTable) return;
    
    auto* nameItem = currentTable->item(row, 0);
    if (!nameItem) return;
    
    HydroProperty prop = static_cast<HydroProperty>(nameItem->data(Qt::UserRole).toInt());
    showPropertyEditor(currentTable, row, prop);
}

void MaterialPropertiesDialog::showPropertyEditor(QTableWidget* table, int row, 
                                                  HydroProperty property) {
    QString propName = toQString(hydroPropertyToString(property));
    RandomValue& rv = properties_[property];
    
    PropertyEditorDialog editor(propName, rv, this);
    if (editor.exec() == QDialog::Accepted) {
        rv = editor.getValue();
        
        // Update table display
        table->item(row, 1)->setText(QString::number(rv.mean, 'g', 6));
        table->item(row, 2)->setText(rv.isRandom ? "Yes" : "No");
        
        if (rv.isRandom) {
            table->item(row, 2)->setForeground(QBrush(QColor(0, 100, 200)));
            table->item(row, 2)->setFont(QFont("Arial", 9, QFont::Bold));
        } else {
            table->item(row, 2)->setForeground(QBrush(Qt::black));
            table->item(row, 2)->setFont(QFont("Arial", 9, QFont::Normal));
        }
    }
}

void MaterialPropertiesDialog::onAccept() {
    if (edtName_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Material name cannot be empty.");
        return;
    }
    
    saveMaterialData();
    accept();
}

void MaterialPropertiesDialog::onImport() {
    QString fileName = QFileDialog::getOpenFileName(
        this, "Import Material Properties", "",
        "Material Files (*.mat);;Text Files (*.txt);;All Files (*.*)");
    
    if (fileName.isEmpty()) return;
    
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Import Error", "Cannot open file: " + file.errorString());
        return;
    }
    
    QTextStream in(&file);
    std::stringstream ss;
    ss << in.readAll().toStdString();
    file.close();
    
    MaterialDefinition importedMaterial;
    if (importedMaterial.deserialize(ss)) {
        material_ = importedMaterial;
        properties_ = material_.properties();
        loadMaterialData();
        
        // Refresh all tables
        QList<HydroProperty> generalProps = {
            HydroProperty::Kx, HydroProperty::Ky, HydroProperty::Kz,
            HydroProperty::Porosity, HydroProperty::SpecificStorage
        };
        updatePropertyTable(tblGeneral_, generalProps);
        
        QList<HydroProperty> unsatProps = {
            HydroProperty::AlphaX, HydroProperty::AlphaY, HydroProperty::AlphaZ,
            HydroProperty::N, HydroProperty::ResidualContent
        };
        updatePropertyTable(tblUnsaturated_, unsatProps);
        
        if (tblSolute_) {
            QList<HydroProperty> soluteProps = {
                HydroProperty::Longitudinal, HydroProperty::Transverse,
                HydroProperty::Diffusion, HydroProperty::BulkDensity,
                HydroProperty::DistributionCoef
            };
            updatePropertyTable(tblSolute_, soluteProps);
        }
        
        QMessageBox::information(this, "Import Successful", "Material properties imported successfully.");
    } else {
        QMessageBox::warning(this, "Import Error", "Failed to parse material file.");
    }
}

void MaterialPropertiesDialog::onExport() {
    QString fileName = QFileDialog::getSaveFileName(
        this, "Export Material Properties", "",
        "Material Files (*.mat);;Text Files (*.txt);;All Files (*.*)");
    
    if (fileName.isEmpty()) return;
    
    // Save current data first
    saveMaterialData();
    
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Error", "Cannot write file: " + file.errorString());
        return;
    }
    
    std::stringstream ss;
    material_.serialize(ss);
    
    QTextStream out(&file);
    out << QString::fromStdString(ss.str());
    file.close();
    
    QMessageBox::information(this, "Export Successful", "Material properties exported successfully.");
}

MaterialDefinition MaterialPropertiesDialog::getMaterial() const {
    return material_;
}

// ========== PropertyEditorDialog ==========

PropertyEditorDialog::PropertyEditorDialog(const QString& propertyName, 
                                           const RandomValue& value,
                                           QWidget* parent)
    : QDialog(parent), propertyName_(propertyName), value_(value) {
    setWindowTitle("Edit Property: " + propertyName);
    setupUI();
}

void PropertyEditorDialog::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    
    auto* formLayout = new QFormLayout();
    
    // Mean value
    edtMean_ = new QLineEdit(QString::number(value_.mean, 'g', 10), this);
    edtMean_->setValidator(new QDoubleValidator(this));
    formLayout->addRow("Mean Value:", edtMean_);
    
    // Random checkbox
    chkRandom_ = new QCheckBox("Use Random Field", this);
    chkRandom_->setChecked(value_.isRandom);
    connect(chkRandom_, &QCheckBox::toggled, this, &PropertyEditorDialog::onRandomToggled);
    formLayout->addRow("", chkRandom_);
    
    mainLayout->addLayout(formLayout);
    
    // Random parameters group
    randomWidget_ = new QWidget(this);
    auto* randomLayout = new QFormLayout(randomWidget_);
    
    edtVariance_ = new QLineEdit(QString::number(value_.variance, 'g', 6), this);
    edtVariance_->setValidator(new QDoubleValidator(0.0, 1e10, 6, this));
    randomLayout->addRow("Variance:", edtVariance_);
    
    edtSeed_ = new QLineEdit(QString::number(value_.seed), this);
    edtSeed_->setValidator(new QIntValidator(0, INT_MAX, this));
    randomLayout->addRow("Random Seed:", edtSeed_);
    
    cmbCovariance_ = new QComboBox(this);
    cmbCovariance_->addItems({
        toQString(covarianceTypeToString(CovarianceType::Exponential)),
        toQString(covarianceTypeToString(CovarianceType::Gaussian)),
        toQString(covarianceTypeToString(CovarianceType::Spherical)),
        toQString(covarianceTypeToString(CovarianceType::Linear))
    });
    cmbCovariance_->setCurrentIndex(static_cast<int>(value_.covarianceType));
    randomLayout->addRow("Covariance Type:", cmbCovariance_);
    
    edtCorrX_ = new QLineEdit(QString::number(value_.correlationScaleX, 'g', 6), this);
    edtCorrX_->setValidator(new QDoubleValidator(0.0, 1e10, 6, this));
    randomLayout->addRow("Correlation Scale X (m):", edtCorrX_);
    
    edtCorrY_ = new QLineEdit(QString::number(value_.correlationScaleY, 'g', 6), this);
    edtCorrY_->setValidator(new QDoubleValidator(0.0, 1e10, 6, this));
    randomLayout->addRow("Correlation Scale Y (m):", edtCorrY_);
    
    edtCorrZ_ = new QLineEdit(QString::number(value_.correlationScaleZ, 'g', 6), this);
    edtCorrZ_->setValidator(new QDoubleValidator(0.0, 1e10, 6, this));
    randomLayout->addRow("Correlation Scale Z (m):", edtCorrZ_);
    
    randomWidget_->setVisible(value_.isRandom);
    mainLayout->addWidget(randomWidget_);
    
    // Buttons
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);
    
    setMinimumWidth(400);
}

void PropertyEditorDialog::onRandomToggled(bool checked) {
    randomWidget_->setVisible(checked);
    adjustSize();
}

RandomValue PropertyEditorDialog::getValue() const {
    RandomValue rv;
    rv.isRandom = chkRandom_->isChecked();
    rv.mean = edtMean_->text().toDouble();
    
    if (rv.isRandom) {
        rv.variance = edtVariance_->text().toDouble();
        rv.seed = edtSeed_->text().toUInt();
        rv.covarianceType = static_cast<CovarianceType>(cmbCovariance_->currentIndex());
        rv.correlationScaleX = edtCorrX_->text().toDouble();
        rv.correlationScaleY = edtCorrY_->text().toDouble();
        rv.correlationScaleZ = edtCorrZ_->text().toDouble();
    }
    
    return rv;
}
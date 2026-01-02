#pragma once

#include <QDialog>
#include <QString>
#include <map>
#include "MaterialDefinition.h"
#include "HydroProperties.h"

class QTabWidget;
class QTableWidget;
class QLineEdit;
class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QPushButton;

/**
 * @brief Material properties dialog with tabs
 * Uses Model::MaterialDefinition and Model::HydroProperty
 */
class MaterialPropertiesDialog : public QDialog {
    Q_OBJECT

public:
    explicit MaterialPropertiesDialog(Model::MaterialDefinition& material, 
                                      bool includeSoluteTransport = false,
                                      QWidget* parent = nullptr);
    ~MaterialPropertiesDialog() override = default;

    // Get updated material definition
    Model::MaterialDefinition getMaterial() const;

private slots:
    void onAccept();
    void onImport();
    void onExport();
    void onPropertyCellDoubleClicked(int row, int column);

private:
    void setupUI(bool includeSoluteTransport);
    void setupGeneralTab();
    void setupUnsaturatedTab();
    void setupSoluteTab();
    void loadMaterialData();
    void saveMaterialData();
    
    // Property group management
    void updatePropertyTable(QTableWidget* table, const QList<Model::HydroProperty>& properties);
    void showPropertyEditor(QTableWidget* table, int row, Model::HydroProperty property);
    
    Model::MaterialDefinition& material_;
    std::map<Model::HydroProperty, Model::RandomValue> properties_;
    
    // UI Components
    QLineEdit* edtName_{nullptr};
    QPushButton* btnColor_{nullptr};
    QCheckBox* chkHomogeneous_{nullptr};
    QComboBox* cmbConstitutive_{nullptr};
    
    QTabWidget* tabWidget_{nullptr};
    QTableWidget* tblGeneral_{nullptr};
    QTableWidget* tblUnsaturated_{nullptr};
    QTableWidget* tblSolute_{nullptr};
    
    QDialogButtonBox* buttonBox_{nullptr};
    QPushButton* btnImport_{nullptr};
    QPushButton* btnExport_{nullptr};
};

/**
 * @brief Property editor dialog for individual property values
 */
class PropertyEditorDialog : public QDialog {
    Q_OBJECT

public:
    explicit PropertyEditorDialog(const QString& propertyName, 
                                  const Model::RandomValue& value,
                                  QWidget* parent = nullptr);
    
    Model::RandomValue getValue() const;

private:
    void setupUI();
    void onRandomToggled(bool checked);
    
    QString propertyName_;
    Model::RandomValue value_;
    
    QCheckBox* chkRandom_{nullptr};
    QLineEdit* edtMean_{nullptr};
    QLineEdit* edtVariance_{nullptr};
    QLineEdit* edtSeed_{nullptr};
    QComboBox* cmbCovariance_{nullptr};
    QLineEdit* edtCorrX_{nullptr};
    QLineEdit* edtCorrY_{nullptr};
    QLineEdit* edtCorrZ_{nullptr};
    QWidget* randomWidget_{nullptr};
};
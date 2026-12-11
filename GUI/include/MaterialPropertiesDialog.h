#pragma once

#include "MaterialDefinition.h"
#include <QDialog>
#include <vector>

class QLineEdit;
class QPushButton;
class QDoubleSpinBox;
class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QSpinBox;
class QGridLayout;

class MaterialPropertiesDialog : public QDialog {
  Q_OBJECT

public:
  explicit MaterialPropertiesDialog(Model::MaterialDefinition& material,
                                    bool isNewMaterial = false,
                                    QWidget* parent = nullptr);
  ~MaterialPropertiesDialog() override = default;

  // Returns why the widgets describe an invalid material (empty when valid); the material is
  // updated only when valid.
  QString validate();

private slots:
  void onColorButtonClicked();
  void onAccept();
  void onHomogeneousChanged(bool checked);
  void onRandomCheckboxChanged(int propertyIndex, bool checked);

private:
  void setupUI();
  void loadMaterialData();
  void setColor(const QColor& color);  // keeps currentColor_ and the swatch in step
  void updateRandomCheckboxVisibility();
  void updateEstimateCheckboxVisibility() const;
  void createPropertyRow(QGridLayout* layout, int& row,
                         const QString& labelText,
                         double defaultValue,
                         double minValue,
                         double maxValue,
                         int decimals,
                         int propertyIndex);

  Model::MaterialDefinition& material_;
  bool isNewMaterial_;

  // Header section
  QLineEdit* editName_{nullptr};
  QPushButton* btnColor_{nullptr};
  QCheckBox* chkHomogeneous_{nullptr};
  QComboBox* cmbConstitutiveModel_{nullptr};
  QGroupBox* transportGroup_{nullptr};

  // Property widgets structure
  struct PropertyWidgets {
    QDoubleSpinBox* spinMean{nullptr};
    QCheckBox* chkRandom{nullptr};
    QCheckBox* chkEstimate{nullptr}; // New: for inverse modeling
    // Extended random field parameters
    QLabel* lblVariance{nullptr};
    QDoubleSpinBox* spinVariance{nullptr};
    QLabel* lblMeanLn{nullptr};
    QDoubleSpinBox* spinMeanLn{nullptr};
    QLabel* lblVarianceLn{nullptr};
    QDoubleSpinBox* spinVarianceLn{nullptr};
    QLabel* lblSeed{nullptr};
    QSpinBox* spinSeed{nullptr};
    QLabel* lblCovType{nullptr};
    QComboBox* cmbCovType{nullptr};
    QLabel* lblCorrX{nullptr};
    QDoubleSpinBox* spinCorrX{nullptr};
    QLabel* lblCorrY{nullptr};
    QDoubleSpinBox* spinCorrY{nullptr};
    QLabel* lblCorrZ{nullptr};
    QDoubleSpinBox* spinCorrZ{nullptr};
    Model::RandomValue initialValue;
    Model::RandomValue readValue() const;
  };

  // Store widgets for all 20 properties
  std::vector<PropertyWidgets> propertyWidgets_;

  QColor currentColor_;
};

#include "ThemeLoader.h"
#include "DialogSizing.h"
#include "MaterialPropertiesDialog.h"
#include "HydroPropertyInput.h"
#include "ProjectManager.h"
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QColorDialog>
#include <QMessageBox>
#include <QScrollArea>
#include <QSignalBlocker>
#include <cmath>
#include <iterator>
#include <tuple>

namespace {
// Lognormal view of a random property: mean(ln)/variance(ln) from mean/variance.
// Signals are blocked on the written spin boxes so the two views do not ping-pong.
template <class W>
void syncLnFromLinear(W& w) {
  const double mean = w.spinMean->value();
  if (mean <= 0.0)
    return;
  const double variance = w.spinVariance->value();
  const double meanSquared = mean * mean;
  const QSignalBlocker blockMeanLn(w.spinMeanLn);
  const QSignalBlocker blockVarianceLn(w.spinVarianceLn);
  w.spinMeanLn->setValue(std::log(meanSquared / std::sqrt(variance + meanSquared)));
  w.spinVarianceLn->setValue(std::log(1.0 + variance / meanSquared));
}

// The inverse: mean/variance from mean(ln)/variance(ln).
template <class W>
void syncLinearFromLn(W& w) {
  const double meanLn = w.spinMeanLn->value();
  const double varianceLn = w.spinVarianceLn->value();
  const QSignalBlocker blockMean(w.spinMean);
  const QSignalBlocker blockVariance(w.spinVariance);
  w.spinMean->setValue(std::exp(meanLn + varianceLn / 2.0));
  w.spinVariance->setValue((std::exp(varianceLn) - 1.0) * std::exp(2.0 * meanLn + varianceLn));
}
}  // namespace
MaterialPropertiesDialog::MaterialPropertiesDialog(Model::MaterialDefinition& material,
                                                   const bool isNewMaterial,
                                                   QWidget* parent)
  : QDialog(parent), material_(material), isNewMaterial_(isNewMaterial) {

  setWindowTitle(isNewMaterial_ ? "New Material Properties" : "Edit Material Properties");
  propertyWidgets_.resize(Model::HYDRO_PROPERTY_COUNT);
  setupUI();
  loadMaterialData();
}

void MaterialPropertiesDialog::createPropertyRow(QGridLayout* layout, int& row,
                                                 const QString& labelText,
                                                 const Model::HydroProperty property) {
  // Main property row: Label | Value | Random | Estimate | Mean(ln) label | Mean(ln) value
  layout->addWidget(new QLabel(labelText), row, 0);

  const int propertyIndex = static_cast<int>(property);
  PropertyWidgets& widgets = propertyWidgets_[propertyIndex];

  widgets.spinMean = new QDoubleSpinBox(this);
  HydroPropertyInput::configure(widgets.spinMean, property);
  static const Model::HydroPropertySet defaults;
  widgets.spinMean->setValue(defaults[property].mean);
  widgets.spinMean->setMinimumWidth(120);
  widgets.spinMean->setMaximumWidth(120);
  connect(widgets.spinMean, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          [this, propertyIndex](double) { syncLnFromLinear(propertyWidgets_[propertyIndex]); });

  layout->addWidget(widgets.spinMean, row, 1);

  widgets.chkRandom = new QCheckBox("Random", this);
  connect(widgets.chkRandom, &QCheckBox::toggled, this,
          [this, propertyIndex](const bool checked) {
            onRandomCheckboxChanged(propertyIndex, checked);
            // Only a user toggle resizes; loading runs before show and keeps the remembered size.
            if (isVisible()) adjustSize();
          });
  layout->addWidget(widgets.chkRandom, row, 2);

  // Estimate checkbox for inverse modeling - MOVED to separate column
  widgets.chkEstimate = new QCheckBox("Estimate", this);
  widgets.chkEstimate->setToolTip("Estimate this parameter during inverse modeling");
  layout->addWidget(widgets.chkEstimate, row, 3);

  // Mean(ln) - same row as main property, initially hidden - MOVED to column 4
  widgets.lblMeanLn = new QLabel("Mean(ln):", this);
  widgets.lblMeanLn->setVisible(false);
  layout->addWidget(widgets.lblMeanLn, row, 4);

  widgets.spinMeanLn = new QDoubleSpinBox(this);
  widgets.spinMeanLn->setRange(-1e10, 1e10);
  widgets.spinMeanLn->setDecimals(10);
  widgets.spinMeanLn->setReadOnly(false);
  widgets.spinMeanLn->setMinimumWidth(120);
  widgets.spinMeanLn->setMaximumWidth(120);
  widgets.spinMeanLn->setVisible(false);

  connect(widgets.spinMeanLn, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          [this, propertyIndex](double) { syncLinearFromLn(propertyWidgets_[propertyIndex]); });

  layout->addWidget(widgets.spinMeanLn, row, 5);
  row++;

  // Row 2: Variance label | Variance | | | Variance(ln) label | Variance(ln)
  widgets.lblVariance = new QLabel("  └─ Variance:", this);
  widgets.lblVariance->setVisible(false);
  layout->addWidget(widgets.lblVariance, row, 0);

  widgets.spinVariance = new QDoubleSpinBox(this);
  widgets.spinVariance->setRange(0.0, 1e10);
  widgets.spinVariance->setDecimals(10);
  widgets.spinVariance->setValue(0.0);
  widgets.spinVariance->setMinimumWidth(120);
  widgets.spinVariance->setMaximumWidth(120);
  widgets.spinVariance->setVisible(false);

  connect(widgets.spinVariance, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          [this, propertyIndex](double) { syncLnFromLinear(propertyWidgets_[propertyIndex]); });

  layout->addWidget(widgets.spinVariance, row, 1);

  widgets.lblVarianceLn = new QLabel("Variance(ln):", this);
  widgets.lblVarianceLn->setVisible(false);
  layout->addWidget(widgets.lblVarianceLn, row, 4);

  widgets.spinVarianceLn = new QDoubleSpinBox(this);
  widgets.spinVarianceLn->setRange(-1e10, 1e10);
  widgets.spinVarianceLn->setDecimals(10);
  widgets.spinVarianceLn->setReadOnly(false);
  widgets.spinVarianceLn->setMinimumWidth(120);
  widgets.spinVarianceLn->setMaximumWidth(120);
  widgets.spinVarianceLn->setVisible(false);

  connect(widgets.spinVarianceLn, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          [this, propertyIndex](double) { syncLinearFromLn(propertyWidgets_[propertyIndex]); });

  layout->addWidget(widgets.spinVarianceLn, row, 5);
  row++;

  // Row 3: Covariance Type label | Cov Type | | | Seed label | Seed
  widgets.lblCovType = new QLabel("  └─ Cov. Type:", this);
  widgets.lblCovType->setVisible(false);
  layout->addWidget(widgets.lblCovType, row, 0);

  widgets.cmbCovType = new QComboBox(this);
  widgets.cmbCovType->addItem("Exponential", static_cast<int>(Model::CovarianceType::Exponential));
  widgets.cmbCovType->addItem("Gaussian", static_cast<int>(Model::CovarianceType::Gaussian));
  widgets.cmbCovType->addItem("Spherical", static_cast<int>(Model::CovarianceType::Spherical));
  widgets.cmbCovType->setMinimumWidth(120);
  widgets.cmbCovType->setMaximumWidth(120);
  widgets.cmbCovType->setVisible(false);
  layout->addWidget(widgets.cmbCovType, row, 1);

  widgets.lblSeed = new QLabel("Seed:", this);
  widgets.lblSeed->setVisible(false);
  layout->addWidget(widgets.lblSeed, row, 4);

  widgets.spinSeed = new QSpinBox(this);
  widgets.spinSeed->setRange(1, 999999);
  widgets.spinSeed->setValue(12345);
  widgets.spinSeed->setMinimumWidth(120);
  widgets.spinSeed->setMaximumWidth(120);
  widgets.spinSeed->setVisible(false);
  layout->addWidget(widgets.spinSeed, row, 5);
  row++;

  // Row 4: Correlation scales - X, Y, Z all in one row
  // Create a horizontal layout for correlation inputs to keep them tight
  auto* corrLayout = new QHBoxLayout();
  corrLayout->setSpacing(5);

  widgets.lblCorrX = new QLabel("  └─ X Corr:", this);
  widgets.lblCorrX->setVisible(false);
  corrLayout->addWidget(widgets.lblCorrX);

  widgets.spinCorrX = new QDoubleSpinBox(this);
  widgets.spinCorrX->setRange(0.01, 10000.0);
  widgets.spinCorrX->setDecimals(4);
  widgets.spinCorrX->setValue(1.0);
  widgets.spinCorrX->setMinimumWidth(80);
  widgets.spinCorrX->setMaximumWidth(80);
  widgets.spinCorrX->setVisible(false);
  corrLayout->addWidget(widgets.spinCorrX);

  corrLayout->addSpacing(15);

  widgets.lblCorrY = new QLabel("Y Corr:", this);
  widgets.lblCorrY->setVisible(false);
  corrLayout->addWidget(widgets.lblCorrY);

  widgets.spinCorrY = new QDoubleSpinBox(this);
  widgets.spinCorrY->setRange(0.01, 10000.0);
  widgets.spinCorrY->setDecimals(4);
  widgets.spinCorrY->setValue(1.0);
  widgets.spinCorrY->setMinimumWidth(80);
  widgets.spinCorrY->setMaximumWidth(80);
  widgets.spinCorrY->setVisible(false);
  corrLayout->addWidget(widgets.spinCorrY);

  corrLayout->addSpacing(15);

  widgets.lblCorrZ = new QLabel("Z Corr:", this);
  widgets.lblCorrZ->setVisible(false);
  corrLayout->addWidget(widgets.lblCorrZ);

  widgets.spinCorrZ = new QDoubleSpinBox(this);
  widgets.spinCorrZ->setRange(0.01, 10000.0);
  widgets.spinCorrZ->setDecimals(4);
  widgets.spinCorrZ->setValue(1.0);
  widgets.spinCorrZ->setMinimumWidth(80);
  widgets.spinCorrZ->setMaximumWidth(80);
  widgets.spinCorrZ->setVisible(false);
  corrLayout->addWidget(widgets.spinCorrZ);

  corrLayout->addStretch();

  // Span columns 0-5 (6 columns total now)
  layout->addLayout(corrLayout, row, 0, 1, 6);
  row++;
}

void MaterialPropertiesDialog::onRandomCheckboxChanged(const int propertyIndex, const bool checked) {
  PropertyWidgets& widgets = propertyWidgets_[propertyIndex];

  // Show/hide extended random field parameters
  for (QWidget* w : std::initializer_list<QWidget*>{
           widgets.lblVariance, widgets.spinVariance, widgets.lblMeanLn, widgets.spinMeanLn,
           widgets.lblVarianceLn, widgets.spinVarianceLn, widgets.lblSeed, widgets.spinSeed,
           widgets.lblCovType, widgets.cmbCovType, widgets.lblCorrX, widgets.spinCorrX,
           widgets.lblCorrY, widgets.spinCorrY, widgets.lblCorrZ, widgets.spinCorrZ}) {
    w->setVisible(checked);
  }
}

void MaterialPropertiesDialog::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);

  // ========== HEADER SECTION ==========
  auto* headerGroup = new QGroupBox("Material Definition", this);
  auto* headerLayout = new QHBoxLayout(headerGroup);

  headerLayout->addWidget(new QLabel("Name:", this));
  editName_ = new QLineEdit(this);
  editName_->setMinimumWidth(120);
  headerLayout->addWidget(editName_);

  headerLayout->addSpacing(10);

  headerLayout->addWidget(new QLabel("Color:", this));
  btnColor_ = new QPushButton("Choose...", this);
  btnColor_->setIconSize(QSize(Theme::colorSwatchSize, Theme::colorSwatchSize));
  btnColor_->setAccessibleName(tr("Material color"));
  connect(btnColor_, &QPushButton::clicked, this, &MaterialPropertiesDialog::onColorButtonClicked);
  headerLayout->addWidget(btnColor_);

  headerLayout->addSpacing(10);

  chkHomogeneous_ = new QCheckBox("Homogeneous", this);
  chkHomogeneous_->setChecked(true);
  connect(chkHomogeneous_, &QCheckBox::toggled, this, &MaterialPropertiesDialog::onHomogeneousChanged);
  headerLayout->addWidget(chkHomogeneous_);

  headerLayout->addSpacing(10);

  headerLayout->addWidget(new QLabel("Model:", this));
  cmbConstitutiveModel_ = new QComboBox(this);
  cmbConstitutiveModel_->addItem("Van Genuchten", static_cast<int>(Model::ConstitutiveModel::VanGenuchten));
  cmbConstitutiveModel_->addItem("Brooks-Corey", static_cast<int>(Model::ConstitutiveModel::BrooksCorey));
  cmbConstitutiveModel_->addItem("Gardner", static_cast<int>(Model::ConstitutiveModel::Gardner));
  cmbConstitutiveModel_->setMinimumWidth(120);
  headerLayout->addWidget(cmbConstitutiveModel_);

  headerLayout->addStretch();
  mainLayout->addWidget(headerGroup);

  // Wrap everything in a scroll area
  auto* scrollArea = new QScrollArea(this);
  scrollArea->setWidgetResizable(true);
  scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

  auto* scrollWidget = new QWidget(scrollArea);
  auto* scrollLayout = new QVBoxLayout(scrollWidget);

  // ========== GROUP 1: Saturated Flow Properties ==========
  auto* saturatedGroup = new QGroupBox("Saturated Flow Properties", this);
  auto* saturatedLayout = new QGridLayout(saturatedGroup);
  int row = 0;

  createPropertyRow(saturatedLayout, row, "Hydraulic Conductivity X:", Model::HydroProperty::Kx);
  createPropertyRow(saturatedLayout, row, "Hydraulic Conductivity Y:", Model::HydroProperty::Ky);
  createPropertyRow(saturatedLayout, row, "Hydraulic Conductivity Z:", Model::HydroProperty::Kz);
  createPropertyRow(saturatedLayout, row, "Porosity:", Model::HydroProperty::Porosity);
  createPropertyRow(saturatedLayout, row, "Specific Storage:", Model::HydroProperty::Ss);

  scrollLayout->addWidget(saturatedGroup);

  // ========== GROUP 2: Relative Conductivity Parameters ==========
  auto* relativeKGroup = new QGroupBox("Relative Conductivity Parameters", this);
  auto* relativeKLayout = new QGridLayout(relativeKGroup);
  row = 0;

  createPropertyRow(relativeKLayout, row, "Alpha X:", Model::HydroProperty::AlphaX);
  createPropertyRow(relativeKLayout, row, "Beta X:", Model::HydroProperty::BetaX);
  createPropertyRow(relativeKLayout, row, "Alpha Y:", Model::HydroProperty::AlphaY);
  createPropertyRow(relativeKLayout, row, "Beta Y:", Model::HydroProperty::BetaY);
  createPropertyRow(relativeKLayout, row, "Alpha Z:", Model::HydroProperty::AlphaZ);
  createPropertyRow(relativeKLayout, row, "Beta Z:", Model::HydroProperty::BetaZ);

  scrollLayout->addWidget(relativeKGroup);

  // ========== GROUP 3: Moisture Release Curve Parameters ==========
  auto* moistureGroup = new QGroupBox("Moisture Release Curve Parameters", this);
  auto* moistureLayout = new QGridLayout(moistureGroup);
  row = 0;

  createPropertyRow(moistureLayout, row, "Alpha M:", Model::HydroProperty::AlphaM);
  createPropertyRow(moistureLayout, row, "Beta m:", Model::HydroProperty::BetaM);
  createPropertyRow(moistureLayout, row, "Saturated Water Content:", Model::HydroProperty::SaturatedContent);
  createPropertyRow(moistureLayout, row, "Residual Water Content:", Model::HydroProperty::ResidualContent);

  scrollLayout->addWidget(moistureGroup);

  // ========== GROUP 4: Transport Parameters ==========
  transportGroup_ = new QGroupBox("Transport Parameters", this);
  auto* transportLayout = new QGridLayout(transportGroup_);
  row = 0;

  createPropertyRow(transportLayout, row, "Longitudinal Dispersivity:", Model::HydroProperty::Longitudinal);
  createPropertyRow(transportLayout, row, "Transverse Dispersivity:", Model::HydroProperty::Transverse);
  createPropertyRow(transportLayout, row, "Molecular Diffusion:", Model::HydroProperty::Diffusion);
  createPropertyRow(transportLayout, row, "Bulk Density:", Model::HydroProperty::BulkDensity);
  createPropertyRow(transportLayout, row, "Distribution Coefficient:", Model::HydroProperty::DistributionCoef);

  scrollLayout->addWidget(transportGroup_);

  auto& settings = Module::ProjectManager::instance().modelSettings();
  transportGroup_->setVisible(settings.hasTransport());

  scrollArea->setWidget(scrollWidget);
  mainLayout->addWidget(scrollArea);

  // ========== DIALOG BUTTONS ==========
  auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  Theme::setRole(buttonBox->button(QDialogButtonBox::Ok), "primary");
  connect(buttonBox, &QDialogButtonBox::accepted, this, &MaterialPropertiesDialog::onAccept);
  connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
  mainLayout->addWidget(buttonBox);

  setMinimumSize(640, 480);
  DialogSizing::rememberSize(this, "MaterialProperties", QSize(760, 640));

  updateEstimateCheckboxVisibility();
}

void MaterialPropertiesDialog::loadMaterialData() {
  editName_->setText(QString::fromStdString(material_.name()));

  setColor(material_.color());

  chkHomogeneous_->setChecked(material_.isHomogeneous());

  int modelIndex = cmbConstitutiveModel_->findData(static_cast<int>(material_.constitutiveModel()));
  if (modelIndex >= 0) {
    cmbConstitutiveModel_->setCurrentIndex(modelIndex);
  }

  // Load all 20 properties

  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    const Model::RandomValue& rv = material_.getProperty(Model::allHydroProperties()[i]);
    PropertyWidgets& widgets = propertyWidgets_[i];

    widgets.spinMean->setValue(rv.mean);
    widgets.chkRandom->setChecked(rv.isRandom);
    widgets.chkEstimate->setChecked(material_.isPropertyEstimated(Model::allHydroProperties()[i])); // Separate from RandomValue
    widgets.spinVariance->setValue(rv.variance);
    widgets.spinSeed->setValue(static_cast<int>(rv.seed));

    int covIndex = widgets.cmbCovType->findData(static_cast<int>(rv.covarianceType));
    if (covIndex >= 0) {
      widgets.cmbCovType->setCurrentIndex(covIndex);
    }

    widgets.spinCorrX->setValue(rv.correlationScaleX);
    widgets.spinCorrY->setValue(rv.correlationScaleY);
    widgets.spinCorrZ->setValue(rv.correlationScaleZ);
  }

  updateRandomCheckboxVisibility();
  for (auto& widgets : propertyWidgets_) {
    widgets.initialValue = widgets.readValue();
  }
}

Model::RandomValue MaterialPropertiesDialog::PropertyWidgets::readValue() const {
  Model::RandomValue value(spinMean->value());
  value.isRandom = chkRandom->isChecked();
  value.variance = spinVariance->value();
  value.seed = static_cast<unsigned int>(spinSeed->value());
  value.covarianceType = static_cast<Model::CovarianceType>(cmbCovType->currentData().toInt());
  value.correlationScaleX = spinCorrX->value();
  value.correlationScaleY = spinCorrY->value();
  value.correlationScaleZ = spinCorrZ->value();
  return value;
}

void MaterialPropertiesDialog::onColorButtonClicked() {
  QColor newColor = QColorDialog::getColor(currentColor_, this, "Choose Material Color");
  if (newColor.isValid()) {
    setColor(newColor);
  }
}

void MaterialPropertiesDialog::setColor(const QColor& color) {
  currentColor_ = color;
  btnColor_->setIcon(Theme::colorSwatch(color));
}

void MaterialPropertiesDialog::onHomogeneousChanged([[maybe_unused]] bool checked) {
  updateRandomCheckboxVisibility();
}

void MaterialPropertiesDialog::updateRandomCheckboxVisibility() {
  bool showRandom = !chkHomogeneous_->isChecked();
  for (size_t i = 0; i < propertyWidgets_.size(); ++i) {
    PropertyWidgets& widgets = propertyWidgets_[i];
    if (widgets.chkRandom) {
      widgets.chkRandom->setVisible(showRandom);
      if (!showRandom && widgets.chkRandom->isChecked()) {
        onRandomCheckboxChanged(static_cast<int>(i), false);
        widgets.chkRandom->setChecked(false);
      }
    }
  }
}

void MaterialPropertiesDialog::updateEstimateCheckboxVisibility() const {
  // Check if we're in inverse model mode
  auto& settings = Module::ProjectManager::instance().modelSettings();
  bool isInverse = settings.isInverse();

  for (auto& widgets : propertyWidgets_) {
    if (widgets.chkEstimate) {
      widgets.chkEstimate->setVisible(isInverse);
    }
  }
}

QString MaterialPropertiesDialog::validate() {
  Model::MaterialDefinition candidate = material_; // commit only when valid
  QString name = editName_->text().trimmed();
  candidate.setName(name.toStdString());
  candidate.setColor(currentColor_);
  candidate.setHomogeneous(chkHomogeneous_->isChecked());
  candidate.setConstitutiveModel(
      static_cast<Model::ConstitutiveModel>(cmbConstitutiveModel_->currentData().toInt()));

  const auto fields = [](const Model::RandomValue& value) {
    return std::tie(value.mean, value.isRandom, value.variance, value.seed, value.covarianceType,
                    value.correlationScaleX, value.correlationScaleY, value.correlationScaleZ);
  };
  for (int index = 0; index < Model::HYDRO_PROPERTY_COUNT; ++index) {
    const auto property = Model::allHydroProperties()[index];
    const auto& widgets = propertyWidgets_[index];
    auto value = widgets.readValue();
    if (fields(value) != fields(widgets.initialValue)) {
      value.property = candidate.getProperty(property).property;
      candidate.setProperty(property, value);
    }
    const bool estimate = widgets.chkEstimate->isChecked();
    if (estimate != candidate.isPropertyEstimated(property)) {
      candidate.setPropertyEstimation(property, estimate);
    }
  }

  if (!candidate.isValid())
    return QString::fromStdString(candidate.validationMessage());
  material_ = candidate;
  return QString();
}

void MaterialPropertiesDialog::onAccept() {
  const QString problem = validate();
  if (!problem.isEmpty()) {
    QMessageBox::warning(this, "Invalid Input", problem);
    if (editName_->text().trimmed().isEmpty())
      editName_->setFocus();
    return;
  }
  accept();
}

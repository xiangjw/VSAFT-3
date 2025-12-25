#include "ResultsPanel.h"
#include <QVBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QFormLayout>

ResultsPanel::ResultsPanel(QWidget* parent) : QWidget(parent) {
    auto layout = new QVBoxLayout(this);

    auto scalarBox = new QGroupBox("Scalar Visualization");
    auto scalarLayout = new QVBoxLayout(scalarBox);
    auto combo = new QComboBox;
    combo->addItems({"None", "Head"});
    scalarLayout->addWidget(new QLabel("Scalar to visualize:"));
    scalarLayout->addWidget(combo);

    auto modelBox = new QGroupBox("Model Settings");
    auto form = new QFormLayout(modelBox);
    auto transientChk = new QCheckBox("Transient");
    auto dtSpin = new QDoubleSpinBox; dtSpin->setRange(1e-6, 1e9); dtSpin->setDecimals(6); dtSpin->setValue(1.0);
    form->addRow(transientChk);
    form->addRow("?t (time step)", dtSpin);

    layout->addWidget(scalarBox);
    layout->addWidget(modelBox);
    layout->addStretch();

    connect(combo, &QComboBox::currentTextChanged, this, [this](const QString& s) { emit signalShowScalar(s); });
    connect(transientChk, &QCheckBox::toggled, this, [this, dtSpin](bool on) { emit signalModelSettingsChanged(on, dtSpin->value()); });
    connect(dtSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
        [this, transientChk](double v) { emit signalModelSettingsChanged(transientChk->isChecked(), v); });
}

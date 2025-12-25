
#include "PropertiesPanel.h"
#include <QDoubleSpinBox>
#include <QFormLayout>

PropertiesPanel::PropertiesPanel(QWidget* parent) : QWidget(parent) {
    auto layout = new QFormLayout(this);
    auto kx = new QDoubleSpinBox; kx->setRange(1e-12, 1e3); kx->setDecimals(8); kx->setValue(1e-5);
    auto ky = new QDoubleSpinBox; ky->setRange(1e-12, 1e3); ky->setDecimals(8); ky->setValue(1e-5);
    auto kz = new QDoubleSpinBox; kz->setRange(1e-12, 1e3); kz->setDecimals(8); kz->setValue(1e-6);
    auto por = new QDoubleSpinBox; por->setRange(0.0, 1.0); por->setDecimals(4); por->setValue(0.25);

    layout->addRow("Kx (m/s)", kx);
    layout->addRow("Ky (m/s)", ky);
    layout->addRow("Kz (m/s)", kz);
    layout->addRow("Porosity (-)", por);

    auto emitChange = [this, kx, ky, kz, por]() {
        emit signalMaterialChanged(kx->value(), ky->value(), kz->value(), por->value());
    };
    connect(kx, qOverload<double>(&QDoubleSpinBox::valueChanged), this, emitChange);
    connect(ky, qOverload<double>(&QDoubleSpinBox::valueChanged), this, emitChange);
    connect(kz, qOverload<double>(&QDoubleSpinBox::valueChanged), this, emitChange);
    connect(por, qOverload<double>(&QDoubleSpinBox::valueChanged), this, emitChange);
}

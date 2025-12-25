#include "ClippingPanel.h"
#include <QVBoxLayout>
#include <QGroupBox>
#include <QCheckBox>
#include <QSlider>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>

static QWidget* makeAxisBox(ClippingPanel* owner, Axis axis) {
    auto box = new QGroupBox(QString("Axis %1").arg(axis == Axis::X ? "X" : axis == Axis::Y ? "Y" : "Z"));
    auto v = new QVBoxLayout(box);
    auto enable = new QCheckBox("Enable clip");
    auto side   = new QComboBox; side->addItems({"From Min", "From Max"});
    auto slider = new QSlider(Qt::Horizontal); slider->setRange(0, 100); slider->setValue(50);
    v->addWidget(enable);
    v->addWidget(new QLabel("Side"));
    v->addWidget(side);
    v->addWidget(new QLabel("Position"));
    v->addWidget(slider);

    QObject::connect(enable, &QCheckBox::toggled, owner, [owner, axis](bool on) {
        emit owner->signalClipEnabled(axis, on);
    });
    QObject::connect(side, &QComboBox::currentTextChanged, owner, [owner, axis](const QString& s) {
        emit owner->signalClipFromMin(axis, s.contains("Min"));
    });
    QObject::connect(slider, &QSlider::valueChanged, owner, [owner, axis](int v) {
        emit owner->signalClipPosition(axis, v / 100.0);
    });
    return box;
}

ClippingPanel::ClippingPanel(QWidget* parent) : QWidget(parent) {
    auto layout = new QVBoxLayout(this);
    layout->addWidget(makeAxisBox(this, Axis::X));
    layout->addWidget(makeAxisBox(this, Axis::Y));
    layout->addWidget(makeAxisBox(this, Axis::Z));
    layout->addStretch();
}

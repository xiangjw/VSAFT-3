
#pragma once
#include <QWidget>
#include "Types.h"

class ClippingPanel : public QWidget {
    Q_OBJECT
public:
    explicit ClippingPanel(QWidget* parent = nullptr);
signals:
    void signalClipEnabled(Axis axis, bool enabled);
    void signalClipPosition(Axis axis, double normalized01);
    void signalClipFromMin(Axis axis, bool fromMin);
};

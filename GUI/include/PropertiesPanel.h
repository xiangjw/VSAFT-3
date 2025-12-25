
#pragma once
#include <QWidget>

class PropertiesPanel : public QWidget {
    Q_OBJECT
public:
    explicit PropertiesPanel(QWidget* parent = nullptr);
signals:
    void signalMaterialChanged(double Kx, double Ky, double Kz, double porosity);
};

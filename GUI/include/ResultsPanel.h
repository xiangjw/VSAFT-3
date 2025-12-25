
#pragma once
#include <QWidget>

class ResultsPanel : public QWidget {
    Q_OBJECT
public:
    explicit ResultsPanel(QWidget* parent = nullptr);
signals:
    void signalShowScalar(const QString& scalarName);
    void signalModelSettingsChanged(bool transient, double dt);
};

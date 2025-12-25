#pragma once
#include <QWidget>
class QLabel;

class InfoPanel : public QWidget {
    Q_OBJECT
public:
    explicit InfoPanel(QWidget* parent = nullptr);
public slots:
    void onFacePicked(long volCellId, long surfCellId, double x, double y, double z);
    void onNodePicked(long pointId, double x, double y, double z);
    void onCellHovered(long cellId, double x, double y, double z);
private:
    QLabel* modeLabel_{};
    QLabel* idLabel_{};
    QLabel* coordLabel_{};
    QLabel* hoverLabel_;
};

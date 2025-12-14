
#include "InfoPanel.h"
#include <QVBoxLayout>
#include <QLabel>

InfoPanel::InfoPanel(QWidget* parent) : QWidget(parent) {
    auto layout = new QVBoxLayout(this);
    modeLabel_ = new QLabel("Mode: -");
    idLabel_   = new QLabel("ID: —");
    coordLabel_= new QLabel("Coord: —");
    layout->addWidget(modeLabel_);
    layout->addWidget(idLabel_);
    layout->addWidget(coordLabel_);
    layout->addStretch();
}
void InfoPanel::onFacePicked(long volCellId, long surfCellId, double x, double y, double z) {
    modeLabel_->setText("Mode: Face selection");
    idLabel_->setText(QString("Face IDs: volume=%1, surface=%2").arg(volCellId).arg(surfCellId));
    coordLabel_->setText(QString("Pick position: (%.6f, %.6f, %.6f)").arg(x).arg(y).arg(z));
}
void InfoPanel::onNodePicked(long pointId, double x, double y, double z) {
    modeLabel_->setText("Mode: Node selection");
    idLabel_->setText(QString("Node ID: %1").arg(pointId));
    coordLabel_->setText(QString("Coordinates: (%.6f, %.6f, %.6f)").arg(x).arg(y).arg(z));
}

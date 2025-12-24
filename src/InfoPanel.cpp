#include "InfoPanel.h"
#include <QVBoxLayout>
#include <QLabel>

InfoPanel::InfoPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(modeLabel_);
    layout->addWidget(idLabel_);
    layout->addWidget(coordLabel_);
    
    // Add hover info label
    hoverLabel_ = new QLabel("Hover: -", this);
    hoverLabel_->setStyleSheet("QLabel { color: #999; font-size: 9pt; }");
    layout->addWidget(hoverLabel_);
    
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
void InfoPanel::onCellHovered(long cellId, double x, double y, double z) {
    if (cellId < 0) {
        hoverLabel_->setText("Hover: -");
    } else {
        hoverLabel_->setText(QString("Hover: Cell %1 @ (%2, %3, %4)")
            .arg(cellId)
            .arg(x, 0, 'f', 2)
            .arg(y, 0, 'f', 2)
            .arg(z, 0, 'f', 2));
    }
}

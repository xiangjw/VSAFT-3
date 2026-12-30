#include "InfoPanel.h"
#include <QVBoxLayout>
#include <QLabel>

InfoPanel::InfoPanel(QWidget* parent) : QWidget(parent) {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);

  label_ = new QLabel(this);
  label_->setTextFormat(Qt::RichText);
  label_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  label_->setWordWrap(true);
  layout->addWidget(label_);

  clearInfo();
}

void InfoPanel::setInfo(const QString& html) const {
  idle_ = false;
  label_->setText(html);
}

void InfoPanel::setPickTarget(const SelectionMode target) const {
  target_ = target;
  if (idle_) {
    clearInfo();
  }
}

void InfoPanel::clearInfo() const {
  label_->setText(target_ == SelectionMode::Node ? tr("<i>Hover over a node</i>") : tr("<i>Hover over a cell</i>"));
  idle_ = true;
}

void InfoPanel::showCellInfo(const QString& title, const long cellId, const double x, const double y, const double z,
                             const QString& material, const QString& propertyName, const double propertyValue) const {
  QString html = QString("<b>%1:</b> %2<br><b>Position:</b> (%3, %4, %5)<br><b>Material:</b> %6")
                 .arg(title)
                 .arg(cellId)
                 .arg(x, 0, 'f', 2)
                 .arg(y, 0, 'f', 2)
                 .arg(z, 0, 'f', 2)
                 .arg(material);
  if (!propertyName.isEmpty()) {
    html += QString("<br><b>%1:</b> %2").arg(propertyName).arg(propertyValue, 0, 'E', 4);
  }
  setInfo(html);
}

void InfoPanel::showNodeInfo(const long long nodeId, const QString& bcType, const double x, const double y,
                             const double z) const {
  setInfo(QString("<b>BC Node:</b> %1<br><b>Position:</b> (%2, %3, %4)<br><b>BC Type:</b> %5")
          .arg(nodeId)
          .arg(x, 0, 'f', 2)
          .arg(y, 0, 'f', 2)
          .arg(z, 0, 'f', 2)
          .arg(bcType));
}

void InfoPanel::showWellInfo(const QString& name, const QString& type, const double x, const double y,
                             const double z) const {
  setInfo(QString("<b>Well:</b> %1<br><b>Type:</b> %2<br><b>Coordinates:</b> (%3, %4, %5)")
          .arg(name)
          .arg(type)
          .arg(x, 0, 'f', 2)
          .arg(y, 0, 'f', 2)
          .arg(z, 0, 'f', 2));
}

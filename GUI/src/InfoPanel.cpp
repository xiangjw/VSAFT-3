#include "InfoPanel.h"
#include <QVBoxLayout>
#include <QTextBrowser>

InfoPanel::InfoPanel(QWidget* parent) : QWidget(parent) {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(5, 5, 5, 5);

  browser_ = new QTextBrowser(this);
  browser_->setOpenExternalLinks(false);
  browser_->setMaximumHeight(120);

  layout->addWidget(browser_);

  clearInfo();
}

void InfoPanel::setInfo(const QString& html) const {
  browser_->setHtml(html);
}

void InfoPanel::clearInfo() const {
  browser_->setHtml("<i>Hover over a cell to see information</i>");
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

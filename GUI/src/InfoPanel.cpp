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
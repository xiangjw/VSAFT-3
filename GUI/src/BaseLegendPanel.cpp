#include "BaseLegendPanel.h"
#include "LegendItemWidget.h"
#include "ThemeLoader.h"
#include <QVBoxLayout>
#include <QScrollArea>
#include <QCheckBox>

BaseLegendPanel::BaseLegendPanel(const QString& title, QWidget* parent)
  : QGroupBox(title, parent) {

  mainLayout_ = new QVBoxLayout(this);
  mainLayout_->setSpacing(2);

  // ✅ NEW: "All" checkbox (two states: on/off)
  allCheckBox_ = new QCheckBox(tr("Show all"), this);
  allCheckBox_->setAccessibleName(tr("Show all %1").arg(title));
  allCheckBox_->setChecked(true);
  allCheckBox_->setTristate(false); // ✅ Only two states
  connect(allCheckBox_, &QCheckBox::toggled, this, &BaseLegendPanel::onAllCheckBoxToggled);
  mainLayout_->addWidget(allCheckBox_);

  // Scroll area for legend items
  scrollArea_ = new QScrollArea(this);
  scrollArea_->setWidgetResizable(true);
  scrollArea_->setFrameShape(QFrame::NoFrame);
  scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  scrollArea_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

  contentWidget_ = new QWidget();
  contentLayout_ = new QVBoxLayout(contentWidget_);
  contentLayout_->setContentsMargins(17, 0, 5, 0);
  contentLayout_->setSpacing(1);
  contentLayout_->addStretch();

  scrollArea_->setWidget(contentWidget_);
  fitItemList();
  mainLayout_->addWidget(scrollArea_);
  Theme::makeCollapsible(this);
}

void BaseLegendPanel::clear() {
  for (auto* item : items_) {
    item->deleteLater();
  }
  items_.clear();
  fitItemList();
  updateAllCheckBoxState();
}

void BaseLegendPanel::addLegendItem(const int id, const QString& name, const QColor& color, const bool visible) {
  if (items_.contains(id)) {
    updateLegendItem(id, name, color);
    return;
  }

  auto* item = new LegendItemWidget(id, name, color, visible, contentWidget_);
  connect(item, &LegendItemWidget::colorChanged, this, &BaseLegendPanel::onItemColorChanged);
  connect(item, &LegendItemWidget::toggled, this, &BaseLegendPanel::onItemToggled);

  contentLayout_->insertWidget(contentLayout_->count() - 1, item);
  items_[id] = item;

  fitItemList();
  updateAllCheckBoxState();
}

void BaseLegendPanel::updateLegendItem(const int id, const QString& name, const QColor& color) const {
  if (auto* item = items_.value(id)) {
    item->setName(name);
    item->setColor(color);
  }
}

void BaseLegendPanel::removeLegendItem(const int id) {
  if (auto* item = items_.take(id)) {
    item->deleteLater();
  }
  fitItemList();
  updateAllCheckBoxState();
}

void BaseLegendPanel::fitItemList() {
  const int rows = qMin(items_.size(), 4);
  const int height = rows == 0 ? 0
      : rows * items_.first()->sizeHint().height() + (rows - 1) * contentLayout_->spacing();
  scrollArea_->setFixedHeight(height);
  allCheckBox_->setEnabled(rows > 0);
  updateGeometry();
}

QColor BaseLegendPanel::getItemColor(const int id) const {
  if (auto* item = items_.value(id)) {
    return item->color();
  }
  return Qt::gray;
}

bool BaseLegendPanel::isItemVisible(const int id) const {
  if (auto* item = items_.value(id)) {
    return item->isChecked();
  }
  return true;
}

void BaseLegendPanel::setItemVisible(const int id, const bool visible) const {
  if (auto* item = items_.value(id)) {
    item->setChecked(visible);
  }
}

void BaseLegendPanel::setAllVisible(const bool visible) {
  updatingAll_ = true;

  for (auto* item : items_) {
    item->setChecked(visible);
  }

  allCheckBox_->setChecked(visible);
  updatingAll_ = false;
}

void BaseLegendPanel::onItemColorChanged(const int id, const QColor color) {
  emit itemColorChanged(id, color);
}

void BaseLegendPanel::onItemToggled(const int id, const bool checked) {
  if (!updatingAll_) {
    updateAllCheckBoxState();
  }
  emit itemVisibilityChanged(id, checked);
}

void BaseLegendPanel::onAllCheckBoxToggled(const bool checked) {
  if (updatingAll_) {
    return;
  }

  // ✅ When "All" checkbox is toggled, set all items to same state
  setAllVisible(checked);
}

void BaseLegendPanel::updateAllCheckBoxState() {
  if (updatingAll_ || items_.isEmpty()) {
    return;
  }

  updatingAll_ = true;

  // ✅ Check if ALL items are checked
  bool allChecked = true;

  for (const auto* item : items_) {
    if (!item->isChecked()) {
      allChecked = false;
      break;
    }
  }

  // ✅ Set "All" checkbox to checked only if ALL items are checked
  allCheckBox_->setChecked(allChecked);

  updatingAll_ = false;
}

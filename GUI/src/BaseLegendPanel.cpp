#include "BaseLegendPanel.h"
#include "LegendItemWidget.h"
#include <QVBoxLayout>
#include <QScrollArea>
#include <QLabel>
#include <QCheckBox>

BaseLegendPanel::BaseLegendPanel(const QString& title, QWidget* parent)
    : QWidget(parent)
    , title_(title) {
    
    mainLayout_ = new QVBoxLayout(this);
    mainLayout_->setContentsMargins(5, 5, 5, 5);
    mainLayout_->setSpacing(2);
    
    // Title
    titleLabel_ = new QLabel(QString("<b>%1</b>").arg(title), this);
    mainLayout_->addWidget(titleLabel_);
    
    // ✅ NEW: "All" checkbox (two states: on/off)
    allCheckBox_ = new QCheckBox("All", this);
    allCheckBox_->setChecked(true);
    allCheckBox_->setTristate(false);  // ✅ Only two states
    connect(allCheckBox_, &QCheckBox::toggled, this, &BaseLegendPanel::onAllCheckBoxToggled);
    mainLayout_->addWidget(allCheckBox_);
    
    // Scroll area for legend items
    scrollArea_ = new QScrollArea(this);
    scrollArea_->setWidgetResizable(true);
    scrollArea_->setFrameShape(QFrame::NoFrame);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    
    contentWidget_ = new QWidget();
    contentLayout_ = new QVBoxLayout(contentWidget_);
    contentLayout_->setContentsMargins(0, 0, 0, 0);
    contentLayout_->setSpacing(1);
    contentLayout_->addStretch();
    
    scrollArea_->setWidget(contentWidget_);
    mainLayout_->addWidget(scrollArea_);
}

void BaseLegendPanel::clear() {
    qDeleteAll(items_);
    items_.clear();
    updateAllCheckBoxState();
}

void BaseLegendPanel::addLegendItem(int id, const QString& name, const QColor& color, bool visible) {
    if (items_.contains(id)) {
        updateLegendItem(id, name, color);
        return;
    }
    
    auto* item = new LegendItemWidget(id, name, color, visible, contentWidget_);
    connect(item, &LegendItemWidget::colorChanged, this, &BaseLegendPanel::onItemColorChanged);
    connect(item, &LegendItemWidget::toggled, this, &BaseLegendPanel::onItemToggled);
    
    contentLayout_->insertWidget(contentLayout_->count() - 1, item);
    items_[id] = item;
    
    updateAllCheckBoxState();
}

void BaseLegendPanel::updateLegendItem(int id, const QString& name, const QColor& color) {
    if (auto* item = items_.value(id)) {
        item->setName(name);
        item->setColor(color);
    }
}

void BaseLegendPanel::removeLegendItem(int id) {
    if (auto* item = items_.take(id)) {
        item->deleteLater();
    }
    updateAllCheckBoxState();
}

QColor BaseLegendPanel::getItemColor(int id) const {
    if (auto* item = items_.value(id)) {
        return item->color();
    }
    return Qt::gray;
}

bool BaseLegendPanel::isItemVisible(int id) const {
    if (auto* item = items_.value(id)) {
        return item->isChecked();
    }
    return true;
}

void BaseLegendPanel::setItemVisible(int id, bool visible) {
    if (auto* item = items_.value(id)) {
        item->setChecked(visible);
    }
}

void BaseLegendPanel::setAllVisible(bool visible) {
    updatingAll_ = true;
    
    for (auto* item : items_) {
        item->setChecked(visible);
    }
    
    allCheckBox_->setChecked(visible);
    updatingAll_ = false;
}

void BaseLegendPanel::onItemColorChanged(int id, QColor color) {
    emit itemColorChanged(id, color);
}

void BaseLegendPanel::onItemToggled(int id, bool checked) {
    if (!updatingAll_) {
        updateAllCheckBoxState();
    }
    emit itemVisibilityChanged(id, checked);
}

void BaseLegendPanel::onAllCheckBoxToggled(bool checked) {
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

#include "BaseLegendPanel.h"
#include "LegendItemWidget.h"
#include <QVBoxLayout>
#include <QScrollArea>
#include <QLabel>
#include <QFrame>

BaseLegendPanel::BaseLegendPanel(const QString& title, QWidget* parent)
    : QWidget(parent)
    , title_(title)
{
    mainLayout_ = new QVBoxLayout(this);
    mainLayout_->setContentsMargins(5, 5, 5, 5);
    mainLayout_->setSpacing(5);
    
    // Title label
    titleLabel_ = new QLabel(QString("<b>%1</b>").arg(title_), this);
    mainLayout_->addWidget(titleLabel_);
    
    // Scroll area for legend items
    scrollArea_ = new QScrollArea(this);
    scrollArea_->setWidgetResizable(true);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea_->setFrameShape(QFrame::NoFrame);
    
    contentWidget_ = new QWidget();
    contentLayout_ = new QVBoxLayout(contentWidget_);
    contentLayout_->setContentsMargins(0, 0, 0, 0);
    contentLayout_->setSpacing(2);
    contentLayout_->addStretch();
    
    scrollArea_->setWidget(contentWidget_);
    mainLayout_->addWidget(scrollArea_);
}

void BaseLegendPanel::clear() {
    // Remove all items
    for (auto* item : items_.values()) {
        contentLayout_->removeWidget(item);
        item->deleteLater();
    }
    items_.clear();
}

void BaseLegendPanel::addLegendItem(int id, const QString& name, const QColor& color, bool visible) {
    // Don't add duplicates
    if (items_.contains(id)) {
        updateLegendItem(id, name, color);
        return;
    }
    
    auto* item = new LegendItemWidget(id, name, color, visible, contentWidget_);
    
    connect(item, &LegendItemWidget::colorChanged, 
            this, &BaseLegendPanel::onItemColorChanged);
    connect(item, &LegendItemWidget::toggled, 
            this, &BaseLegendPanel::onItemToggled);
    
    // Insert before the stretch
    contentLayout_->insertWidget(contentLayout_->count() - 1, item);
    items_[id] = item;
}

void BaseLegendPanel::updateLegendItem(int id, const QString& name, const QColor& color) {
    if (items_.contains(id)) {
        items_[id]->setName(name);
        items_[id]->setColor(color);
    }
}

void BaseLegendPanel::removeLegendItem(int id) {
    if (items_.contains(id)) {
        auto* item = items_.take(id);
        contentLayout_->removeWidget(item);
        item->deleteLater();
    }
}

QColor BaseLegendPanel::getItemColor(int id) const {
    if (items_.contains(id)) {
        return items_[id]->color();
    }
    return QColor();
}

bool BaseLegendPanel::isItemVisible(int id) const {
    if (items_.contains(id)) {
        return items_[id]->isChecked();
    }
    return true;
}

void BaseLegendPanel::setItemVisible(int id, bool visible) {
    if (items_.contains(id)) {
        items_[id]->setChecked(visible);
    }
}

void BaseLegendPanel::onItemColorChanged(int id, QColor color) {
    emit itemColorChanged(id, color);
}

void BaseLegendPanel::onItemToggled(int id, bool checked) {
    emit itemVisibilityChanged(id, checked);
}

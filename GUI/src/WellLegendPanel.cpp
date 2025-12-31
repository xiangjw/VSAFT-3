#include "WellLegendPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QFrame>

WellLegendPanel::WellLegendPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void WellLegendPanel::setupUI() {
    mainLayout_ = new QVBoxLayout(this);
    mainLayout_->setContentsMargins(5, 5, 5, 5);
    mainLayout_->setSpacing(5);
    
    // Title
    titleLabel_ = new QLabel("<b>Well Status</b>", this);
    mainLayout_->addWidget(titleLabel_);
    
    // Add separator
    auto* separator = new QFrame(this);
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    mainLayout_->addWidget(separator);
    
    // Create legend items for each category
    for (int i = 0; i < 4; ++i) {
        auto* itemLayout = new QHBoxLayout();
        itemLayout->setSpacing(5);
        
        // Checkbox
        items_[i].checkbox = new QCheckBox(this);
        items_[i].checkbox->setChecked(true);
        items_[i].checkbox->setFixedWidth(20);
        items_[i].checkbox->setToolTip("Toggle visibility");
        
        // Color button
        items_[i].colorButton = new QPushButton(this);
        items_[i].colorButton->setFixedSize(40, 20);
        items_[i].colorButton->setCursor(Qt::PointingHandCursor);
        items_[i].colorButton->setEnabled(false);  // Color is fixed for well categories
        items_[i].color = getDefaultColor(i);
        
        QString colorStyle = QString(
            "QPushButton {"
            "  background-color: rgb(%1, %2, %3);"
            "  border: 1px solid #888;"
            "  border-radius: 2px;"
            "}"
        ).arg(items_[i].color.red()).arg(items_[i].color.green()).arg(items_[i].color.blue());
        items_[i].colorButton->setStyleSheet(colorStyle);
        
        // Name label
        items_[i].nameLabel = new QLabel(getCategoryName(i), this);
        
        // Count label
        items_[i].countLabel = new QLabel("(0)", this);
        items_[i].countLabel->setStyleSheet("QLabel { color: #888; }");
        
        itemLayout->addWidget(items_[i].checkbox);
        itemLayout->addWidget(items_[i].colorButton);
        itemLayout->addWidget(items_[i].nameLabel, 1);
        itemLayout->addWidget(items_[i].countLabel);
        
        mainLayout_->addLayout(itemLayout);
        
        // Connect checkbox
        connect(items_[i].checkbox, &QCheckBox::toggled, this, [this, i](bool checked) {
            emit categoryVisibilityChanged(i, checked);
        });
    }
    
    mainLayout_->addStretch();
}

void WellLegendPanel::updateCounts(int notUsed, int pumpingOnly, int monitoringOnly, int both) {
    updateCategoryCount(PumpingOnly, pumpingOnly);
    updateCategoryCount(MonitoringOnly, monitoringOnly);
    updateCategoryCount(Both, both);
    updateCategoryCount(NotUsed, notUsed);
}

void WellLegendPanel::updateCategoryCount(int category, int count) {
    if (category >= 0 && category < 4) {
        items_[category].countLabel->setText(QString("(%1)").arg(count));
    }
}

QString WellLegendPanel::getCategoryName(int category) const {
    switch (category) {
        case PumpingOnly:
            return "Pumping Wells";
        case MonitoringOnly:
            return "Monitoring Wells";
        case Both:
            return "Pumping & Monitoring";
        case NotUsed:
            return "Not Used";
        default:
            return "Unknown";
    }
}

QColor WellLegendPanel::getDefaultColor(int category) const {
    switch (category) {
        case PumpingOnly:
            return QColor(255, 0, 0);      // Red - pumping
        case MonitoringOnly:
            return QColor(0, 0, 255);      // Blue - monitoring
        case Both:
            return QColor(255, 128, 0);    // Orange - both
        case NotUsed:
            return QColor(128, 128, 128);  // Gray - not used
        default:
            return QColor(0, 0, 0);
    }
}

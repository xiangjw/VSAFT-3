#include "LegendItemWidget.h"
#include <QHBoxLayout>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QColorDialog>

LegendItemWidget::LegendItemWidget(int id, const QString& name, const QColor& color,
                                   bool checked, QWidget* parent)
    : QWidget(parent), id_(id), name_(name), color_(color)
{
    layout_ = new QHBoxLayout(this);
    layout_->setContentsMargins(2, 2, 2, 2);
    layout_->setSpacing(4);
    
    // Checkbox
    checkBox_ = new QCheckBox(this);
    checkBox_->setChecked(checked);
    checkBox_->setFixedSize(20, 20);
    checkBox_->setCursor(Qt::PointingHandCursor);
    checkBox_->setStyleSheet(""); 
    connect(checkBox_, &QCheckBox::toggled, this, &LegendItemWidget::onCheckBoxToggled);
    
    // Color button
    colorButton_ = new QPushButton(this);
    colorButton_->setFixedSize(20, 20);
    updateColorButtonStyle();
    connect(colorButton_, &QPushButton::clicked, this, &LegendItemWidget::onColorButtonClicked);
    
    // Name label
    nameLabel_ = new QLabel(name, this);
    
    // Count label (initially hidden or showing 0)
    //countLabel_ = new QLabel("(0)", this);
    //countLabel_->setStyleSheet("QLabel { color: gray; font-size: 9pt; }");
    
    layout_->addWidget(checkBox_);
    layout_->addWidget(colorButton_);
    layout_->addWidget(nameLabel_);
    //layout_->addWidget(countLabel_);
    layout_->addStretch();
}

bool LegendItemWidget::isChecked() const {
    return checkBox_ ? checkBox_->isChecked() : false;
}

void LegendItemWidget::setName(const QString& name) {
    name_ = name;
    if (nameLabel_) {
        nameLabel_->setText(name);
    }
}

void LegendItemWidget::setColor(const QColor& color) {
    color_ = color;
    updateColorButtonStyle();
    emit colorChanged(id_, color_);
}

void LegendItemWidget::setChecked(bool checked) {
    if (checkBox_) {
        checkBox_->setChecked(checked);
    }
}

void LegendItemWidget::updateCount(int count) {
  Q_UNUSED(count);
  /* if (countLabel_) {
        countLabel_->setText(QString("(%1)").arg(count));
    }*/
}

void LegendItemWidget::updateColorButtonStyle() {
    if (colorButton_) {
        colorButton_->setStyleSheet(
            QString("QPushButton { background-color: %1; border: 1px solid #555; }")
            .arg(color_.name())
        );
    }
}

void LegendItemWidget::onColorButtonClicked() {
    QColor newColor = QColorDialog::getColor(color_, this, tr("Select Color"));
    if (newColor.isValid() && newColor != color_) {
        setColor(newColor);
    }
}

void LegendItemWidget::onCheckBoxToggled(bool checked) {
    emit toggled(id_, checked);
}

#include "LegendItemWidget.h"
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QColorDialog>

LegendItemWidget::LegendItemWidget(int id, const QString& name, const QColor& color, 
                                   bool checked, QWidget* parent)
    : QWidget(parent)
    , id_(id)
    , name_(name)
    , color_(color)
{
    layout_ = new QHBoxLayout(this);
    layout_->setContentsMargins(0, 2, 0, 2);
    layout_->setSpacing(5);
    
    // Checkbox for visibility toggle
    checkBox_ = new QCheckBox(this);
    checkBox_->setChecked(checked);
    checkBox_->setFixedWidth(20);
    checkBox_->setToolTip("Toggle visibility");
    
    // Color button
    colorButton_ = new QPushButton(this);
    colorButton_->setFixedSize(40, 20);
    colorButton_->setToolTip("Click to change color");
    colorButton_->setCursor(Qt::PointingHandCursor);
    updateColorButtonStyle();
    
    // Name label
    nameLabel_ = new QLabel(name_, this);
    nameLabel_->setToolTip(name_);
    
    layout_->addWidget(checkBox_);
    layout_->addWidget(colorButton_);
    layout_->addWidget(nameLabel_, 1);  // Stretch factor 1
    
    connect(checkBox_, &QCheckBox::toggled, this, &LegendItemWidget::onCheckBoxToggled);
    connect(colorButton_, &QPushButton::clicked, this, &LegendItemWidget::onColorButtonClicked);
}

bool LegendItemWidget::isChecked() const {
    return checkBox_->isChecked();
}

void LegendItemWidget::setName(const QString& name) {
    name_ = name;
    nameLabel_->setText(name);
    nameLabel_->setToolTip(name);
}

void LegendItemWidget::setColor(const QColor& color) {
    color_ = color;
    updateColorButtonStyle();
}

void LegendItemWidget::setChecked(bool checked) {
    checkBox_->setChecked(checked);
}

void LegendItemWidget::onColorButtonClicked() {
    QColorDialog dialog(color_, this);
    dialog.setWindowTitle("Select Color");
    
    if (dialog.exec() == QDialog::Accepted) {
        QColor newColor = dialog.selectedColor();
        if (newColor.isValid() && newColor != color_) {
            color_ = newColor;
            updateColorButtonStyle();
            emit colorChanged(id_, color_);
        }
    }
}

void LegendItemWidget::onCheckBoxToggled(bool checked) {
    emit toggled(id_, checked);
}

void LegendItemWidget::updateColorButtonStyle() {
    QString styleSheet = QString(
        "QPushButton {"
        "  background-color: rgb(%1, %2, %3);"
        "  border: 1px solid #888;"
        "  border-radius: 2px;"
        "}"
        "QPushButton:hover {"
        "  border: 1px solid #000;"
        "}"
    ).arg(color_.red()).arg(color_.green()).arg(color_.blue());
    
    colorButton_->setStyleSheet(styleSheet);
}

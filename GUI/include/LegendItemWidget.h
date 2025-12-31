#pragma once

#include <QWidget>
#include <QColor>
#include <QString>

class QCheckBox;
class QPushButton;
class QLabel;
class QHBoxLayout;

/**
 * @brief Base class for legend items with checkbox, color button, and label
 * 
 * Each legend item displays:
 * - Checkbox for visibility toggle
 * - Color button for color selection
 * - Label with item name
 */
class LegendItemWidget : public QWidget {
    Q_OBJECT

public:
    explicit LegendItemWidget(int id, const QString& name, const QColor& color, 
                             bool checked = true, QWidget* parent = nullptr);
    ~LegendItemWidget() override = default;

    int id() const { return id_; }
    QString name() const { return name_; }
    QColor color() const { return color_; }
    bool isChecked() const;
    
    void setName(const QString& name);
    void setColor(const QColor& color);
    void setChecked(bool checked);

signals:
    void colorChanged(int id, QColor color);
    void toggled(int id, bool checked);

private slots:
    void onColorButtonClicked();
    void onCheckBoxToggled(bool checked);

private:
    void updateColorButtonStyle();

    int id_;
    QString name_;
    QColor color_;
    
    QCheckBox* checkBox_{nullptr};
    QPushButton* colorButton_{nullptr};
    QLabel* nameLabel_{nullptr};
    QHBoxLayout* layout_{nullptr};
};

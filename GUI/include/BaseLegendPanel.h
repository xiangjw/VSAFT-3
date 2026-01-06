#pragma once

#include <QWidget>
#include <QMap>
#include <QColor>
#include <QString>

class QVBoxLayout;
class QScrollArea;
class QLabel;
class QCheckBox;
class LegendItemWidget;

/**
 * @brief Base class for legend panels (Materials, Boundaries, Wells)
 * 
 * Provides common functionality for displaying legend items with:
 * - Checkboxes for visibility toggle
 * - Color swatches for color selection
 * - Labels for item names
 * - "All" checkbox to show/hide all items
 */
class BaseLegendPanel : public QWidget {
    Q_OBJECT

public:
    explicit BaseLegendPanel(const QString& title, QWidget* parent = nullptr);
    ~BaseLegendPanel() override = default;

    void clear();
    QColor getItemColor(int id) const;
    bool isItemVisible(int id) const;
    void setItemVisible(int id, bool visible);
    
    // ✅ Set all items visible/invisible
    void setAllVisible(bool visible);

signals:
    void itemColorChanged(int id, QColor color);
    void itemVisibilityChanged(int id, bool visible);

protected:
    void addLegendItem(int id, const QString& name, const QColor& color, bool visible = true);
    void updateLegendItem(int id, const QString& name, const QColor& color);
    void removeLegendItem(int id);

    const QMap<int, LegendItemWidget*>& getItems() const { return items_; }
    // Protected access to items for derived classes
    LegendItemWidget* getItem(int id) const { return items_.value(id, nullptr); }
    QList<int> getAllItemIds() const { return items_.keys(); }
    
    QString title() const { return title_; }

private slots:
    void onItemColorChanged(int id, QColor color);
    void onItemToggled(int id, bool checked);
    void onAllCheckBoxToggled(bool checked);  // ✅ NEW

private:
    void updateAllCheckBoxState();  // ✅ NEW: Update "All" checkbox based on items

    QString title_;
    QVBoxLayout* mainLayout_{nullptr};
    QLabel* titleLabel_{nullptr};
    QCheckBox* allCheckBox_{nullptr};  // ✅ NEW: "All" checkbox
    QWidget* contentWidget_{nullptr};
    QVBoxLayout* contentLayout_{nullptr};
    QScrollArea* scrollArea_{nullptr};
    
    QMap<int, LegendItemWidget*> items_;
    bool updatingAll_{false};  // ✅ NEW: Prevent recursion
};

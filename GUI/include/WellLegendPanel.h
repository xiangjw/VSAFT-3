#pragma once

#include "BaseLegendPanel.h"
#include <QWidget>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QColor>

class QVBoxLayout;

/**
 * @brief Well legend panel showing assignment status in current stress
 * 
 * Shows 4 categories:
 * - Pumping Wells
 * - Monitoring Wells  
 * - Pumping & Monitoring Wells (both)
 * - Not Used (defined but not assigned)
 */
class WellLegendPanel : public QWidget {
    Q_OBJECT

public:
    explicit WellLegendPanel(QWidget* parent = nullptr);
    ~WellLegendPanel() override = default;
    
    /**
     * @brief Update the counts for each well category
     * @param notUsed Number of wells defined but not assigned in current stress
     * @param pumpingOnly Number of wells used only for pumping
     * @param monitoringOnly Number of wells used only for monitoring
     * @param both Number of wells used for both pumping and monitoring
     */
    void updateCounts(int notUsed, int pumpingOnly, int monitoringOnly, int both);

signals:
    void categoryVisibilityChanged(int category, bool visible);
    void wellVisibilityChanged(int wellId, bool visible);

private:
    QVBoxLayout* mainLayout_{nullptr};
    QLabel* titleLabel_{nullptr};
    
    // Legend items for each category
    QWidget* createLegendItem(const QString& name, const QColor& color, int category);
    
    struct CategoryItem {
        QCheckBox* checkbox{nullptr};
        QPushButton* colorButton{nullptr};
        QLabel* nameLabel{nullptr};
        QLabel* countLabel{nullptr};
        QColor color;
    };
    
    // 4 categories
    enum Category {
        PumpingOnly = 0,
        MonitoringOnly = 1,
        Both = 2,
        NotUsed = 3
    };
    
    CategoryItem items_[4];
    
    void setupUI();
    void updateCategoryCount(int category, int count);
    QString getCategoryName(int category) const;
    QColor getDefaultColor(int category) const;
};

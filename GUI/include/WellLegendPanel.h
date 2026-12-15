#pragma once

#include "BaseLegendPanel.h"
#include <QGroupBox>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QColor>
#include "WellClassifier.h"

class QVBoxLayout;


class WellLegendPanel : public QGroupBox {
  Q_OBJECT

public:
  explicit WellLegendPanel(QWidget* parent = nullptr);
  ~WellLegendPanel() override = default;

  void updateCounts(const WellClassifier::Counts& counts);
  QMap<QString, bool> getVisibilityStates() const;
  void setVisibilityStates(const QMap<QString, bool>& states) const;
signals:
  void wellVisibilityChanged(int wellId, bool visible);
  void wellTypeVisibilityChanged(const QString& wellType, bool visible);

private:
  QVBoxLayout* mainLayout_{nullptr};
  bool hasWells_{false};
  QCheckBox* allCheckbox_{nullptr};  // "All Wells" checkbox

  struct CategoryItem {
    QCheckBox* checkbox{nullptr};
    QPushButton* colorButton{nullptr};
    QLabel* nameLabel{nullptr};
    QLabel* countLabel{nullptr};
  };

  CategoryItem items_[4];  // indexed by int(WellClassifier::Category)
  // Row order in the legend.
  static constexpr WellClassifier::Category kCategories[4] = {
      WellClassifier::Category::Pumping, WellClassifier::Category::Monitoring,
      WellClassifier::Category::Both, WellClassifier::Category::NotAssigned};

  const CategoryItem& item(WellClassifier::Category category) const { return items_[static_cast<int>(category)]; }
  CategoryItem& item(WellClassifier::Category category) { return items_[static_cast<int>(category)]; }
  void setupUI();
  void updateAllCheckboxState() const;  // Update "All" checkbox based on individual states
};

#pragma once

#include "BaseLegendPanel.h"
#include <QGroupBox>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <iterator>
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

  // Row order in the legend.
  static constexpr WellClassifier::Category kCategories[4] = {
      WellClassifier::Category::Pumping, WellClassifier::Category::Monitoring,
      WellClassifier::Category::Both, WellClassifier::Category::NotAssigned};
  // Both must stay the last enum value, so a category inserted before it fails here without a row.
  // This does not catch a category appended after Both or a duplicate in kCategories.
  static_assert(static_cast<int>(WellClassifier::Category::Both) + 1 == static_cast<int>(std::size(kCategories)),
                "WellLegendPanel needs one row per WellClassifier::Category");
  // Indexed by int(WellClassifier::Category); sized from kCategories so the two cannot drift apart.
  CategoryItem items_[std::size(kCategories)];

  const CategoryItem& item(WellClassifier::Category category) const { return items_[static_cast<int>(category)]; }
  CategoryItem& item(WellClassifier::Category category) { return items_[static_cast<int>(category)]; }
  void setupUI();
  void updateAllCheckboxState() const;  // Update "All" checkbox based on individual states
};

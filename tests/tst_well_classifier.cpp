#include <QtTest/QtTest>
#include "WellClassifier.h"

using namespace WellClassifier;

class TstWellClassifier : public QObject {
  Q_OBJECT

private slots:
  void everyCombinationClassifiesAsSpecified() {
    for (int bits = 0; bits < 16; ++bits) {
      const bool present = bits & 1, active = bits & 2, pumping = bits & 4, monitoring = bits & 8;
      Category expected = Category::NotAssigned;
      if (present && active) {
        if (pumping && monitoring) expected = Category::Both;
        else if (pumping) expected = Category::Pumping;
        else if (monitoring) expected = Category::Monitoring;
      }
      QCOMPARE(classify(present, active, pumping, monitoring), expected);
    }
  }
  void activeWellWithNoRoleIsNotAssigned() {
    QCOMPARE(classify(true, true, false, false), Category::NotAssigned);
  }
  void labelsAreUserFacing() {
    QCOMPARE(label(Category::NotAssigned), QString("Not Assigned"));
    QCOMPARE(label(Category::Pumping), QString("Pumping"));
    QCOMPARE(label(Category::Monitoring), QString("Monitoring"));
    QCOMPARE(label(Category::Both), QString("Pumping & Monitoring"));
  }
  void visibilityKeysMatchSavedProjects() {
    QCOMPARE(visibilityKey(Category::NotAssigned), QString("NotAssigned"));
    QCOMPARE(visibilityKey(Category::Pumping), QString("Pumping"));
    QCOMPARE(visibilityKey(Category::Monitoring), QString("Monitoring"));
    QCOMPARE(visibilityKey(Category::Both), QString("Both"));
  }
  void countsTallyEachCategory() {
    Counts c;
    for (auto cat : {Category::NotAssigned, Category::NotAssigned, Category::Pumping, Category::Monitoring,
                     Category::Both, Category::Both, Category::Both})
      c.add(cat);
    QCOMPARE(c.notAssigned, 2);
    QCOMPARE(c.pumping, 1);
    QCOMPARE(c.monitoring, 1);
    QCOMPARE(c.both, 3);
  }
};

QTEST_APPLESS_MAIN(TstWellClassifier)
#include "tst_well_classifier.moc"

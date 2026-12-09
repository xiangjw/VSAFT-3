#include <QtTest/QtTest>
#include "AxisCoordinates.h"

class TstRefinementLevel : public QObject {
  Q_OBJECT
private slots:
  void missingZeroAndOneMeanUnsplit() {
    const std::vector<unsigned char> levels{0, 1, 7};
    QCOMPARE(Model::refinementLevel(levels, 0), 1);
    QCOMPARE(Model::refinementLevel(levels, 1), 1);
    QCOMPARE(Model::refinementLevel(levels, 2), 7);
    QCOMPARE(Model::refinementLevel(levels, 3), 1); // levels may be shorter than the layer count
    QCOMPARE(Model::refinementLevel({}, 0), 1);
  }
};

QTEST_GUILESS_MAIN(TstRefinementLevel)
#include "tst_refinement_level.moc"

#include <QtTest/QtTest>
#include "ViewPanel.h"

class TstViewPanel : public QObject {
  Q_OBJECT
private slots:
  void restoresClampedRangeWhenLayersReturn() {
    ViewPanel panel;
    panel.updateLayerRange(5);
    panel.setLayerRange(3, 4);
    panel.keepLayerRange(2);
    QCOMPARE(panel.getMinLayer(), 2);
    QCOMPARE(panel.getMaxLayer(), 2);
    panel.keepLayerRange(5);
    QCOMPARE(panel.getMinLayer(), 3);
    QCOMPARE(panel.getMaxLayer(), 4);
  }
};

QTEST_MAIN(TstViewPanel)
#include "tst_view_panel.moc"

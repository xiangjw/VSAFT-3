#include <QtTest/QtTest>
#include <QCheckBox>
#include <QGroupBox>
#include <QSpinBox>
#include <QVBoxLayout>
#include "ViewPanel.h"

class TstViewPanel : public QObject {
  Q_OBJECT
private slots:
  void layerRangeSitsWithVisibilityNotCamera() {
    ViewPanel panel;
    QVBoxLayout host;
    panel.addVisibilityControls(&host);  // the main window does this when it builds the sidebar
    QSpinBox* first = nullptr;
    for (auto* spin : panel.findChildren<QSpinBox*>())
      if (spin->accessibleName() == "First visible layer") first = spin;
    QVERIFY(first);

    QGroupBox* visibility = nullptr;
    for (auto* group : panel.findChildren<QGroupBox*>())
      if (group->title() == "Visibility") visibility = group;
    QVERIFY(visibility);
    QVERIFY(visibility->isAncestorOf(first));
  }

  void applyToAllLayersDescribesTheViewAxis() {
    ViewPanel panel;
    QCheckBox* apply = nullptr;
    for (auto* box : panel.findChildren<QCheckBox*>())
      if (box->text() == "Apply to all layers") apply = box;
    QVERIFY(apply);
    QVERIFY(!apply->toolTip().contains("visible"));
    QVERIFY(apply->toolTip().contains("view direction"));
  }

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

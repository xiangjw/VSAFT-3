#include <QtTest/QtTest>
#include <QCheckBox>
#include <QGroupBox>
#include <QPushButton>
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

  // The pick buttons name the Tools menu shortcuts, so they are learnable without opening the menu.
  void pickButtonsNameTheirShortcuts() {
    ViewPanel panel;
    const QHash<QString, QString> keys{
        {"Node Picking", "Ctrl+1"}, {"Cell Picking", "Ctrl+2"}, {"Polygon Selection", "Ctrl+3"}};
    int found = 0;
    for (auto* button : panel.findChildren<QPushButton*>()) {
      if (!keys.contains(button->accessibleName())) continue;
      QVERIFY2(button->toolTip().contains(keys[button->accessibleName()]), qPrintable(button->accessibleName()));
      ++found;
    }
    QCOMPARE(found, 3);
  }

  // With no grid the layer range is inert, so it is disabled and says why.
  void layerRangeIsDisabledUntilAGridExists() {
    ViewPanel panel;
    QList<QSpinBox*> spins;
    for (auto* spin : panel.findChildren<QSpinBox*>())
      if (spin->accessibleName().endsWith("visible layer")) spins << spin;
    QCOMPARE(spins.size(), 2);
    for (auto* spin : spins) {
      QVERIFY(!spin->isEnabled());
      QVERIFY(spin->toolTip().contains("grid"));
    }
    panel.updateLayerRange(5);
    for (auto* spin : spins) {
      QVERIFY(spin->isEnabled());
      QVERIFY(!spin->toolTip().contains("grid"));
    }
    panel.updateLayerRange(0);
    for (auto* spin : spins) QVERIFY(!spin->isEnabled());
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

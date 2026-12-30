#include <QtTest/QtTest>
#include <QLabel>
#include "InfoPanel.h"
#include "Types.h"

class TstInfoPanel : public QObject {
  Q_OBJECT
  static QString text(const InfoPanel& panel) { return panel.findChild<QLabel*>()->text(); }
private slots:
  void idleHintFollowsPickTarget() {
    InfoPanel panel;
    QVERIFY(text(panel).contains("cell"));
    panel.setPickTarget(SelectionMode::Node);
    QVERIFY(text(panel).contains("node"));
    panel.setPickTarget(SelectionMode::None);
    QVERIFY(text(panel).contains("cell"));
  }
  void pickTargetKeepsShownInfo() {
    InfoPanel panel;
    panel.setInfo("<b>Selected Node ID:</b> 7");
    panel.setPickTarget(SelectionMode::Node);
    QVERIFY(text(panel).contains("Selected Node ID"));
    panel.clearInfo();
    QVERIFY(text(panel).contains("node"));
  }
};

QTEST_MAIN(TstInfoPanel)
#include "tst_info_panel.moc"

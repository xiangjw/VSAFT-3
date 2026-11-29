#include <QtTest/QtTest>
#include "ProjectStatusBar.h"

class TstProjectStatusBar : public QObject {
  Q_OBJECT

private slots:
  void selectionFeedbackTracksDeselection() {
    ProjectStatusBar bar;
    bar.showNodeSelection(12, true);
    QCOMPARE(bar.currentMessage(), QString("Node 12 selected"));
    bar.showNodeSelection(12, false);
    QCOMPARE(bar.currentMessage(), QString("Node 12 deselected"));
  }

  void temporaryMessagesReturnToReady() {
    ProjectStatusBar bar;
    bar.showMessage("View set to: Top", 10);
    QTRY_COMPARE_WITH_TIMEOUT(bar.currentMessage(), QString("Ready"), 300);
  }
};

QTEST_MAIN(TstProjectStatusBar)
#include "tst_project_status_bar.moc"

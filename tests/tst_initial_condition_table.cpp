#include <QtTest/QtTest>
#include <QLineEdit>
#include <QTableWidget>
#include "InitialConditionTableDialog.h"
#include "ProjectManager.h"

class TstInitialConditionTable : public QObject {
  Q_OBJECT
private slots:
  void editingPreservesSmallValues() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    InitialConditionTableDialog dialog;
    dialog.show();
    auto* table = dialog.findChild<QTableWidget*>();
    QVERIFY(table);
    table->editItem(table->item(0, 2));
    auto* editor = table->findChild<QLineEdit*>();
    QVERIFY(editor);
    QTest::keyClick(editor, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClicks(editor, "0.00012345");
    QTest::keyClick(editor, Qt::Key_Return);
    QTRY_COMPARE(table->item(0, 2)->data(Qt::DisplayRole).toDouble(), 0.00012345);
    QVERIFY(dialog.saveTable());
    QCOMPARE(project.initialConditionData().getNodeState(0).flux().value_or(0.0), 0.00012345);
  }
};

QTEST_MAIN(TstInitialConditionTable)
#include "tst_initial_condition_table.moc"

#include <QtTest/QtTest>
#include <QComboBox>
#include "BCManagerPanel.h"
#include "BoundaryConditionData.h"
#include "ProjectFile.h"
#include "ProjectManager.h"

class TstBCManagerPanel : public QObject {
  Q_OBJECT
private slots:
  void assignComboFollowsProjectLoad() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QComboBox combo;
    BCManagerPanel::populateAssignCombo(&combo);
    connect(&project.bcData(), &Model::BoundaryConditionData::bcsChanged, &combo,
            [&combo] { BCManagerPanel::populateAssignCombo(&combo); });
    QVERIFY(Module::loadProjectFile(QString::fromUtf8(VSAFT_EXAMPLES_DIR) + "/test1.vsp").ok());
    const auto& conditions = project.bcData().getAllBCs();
    QVERIFY(!conditions.empty());
    for (const auto& condition : conditions) QVERIFY(combo.findData(condition.getId()) >= 0);
    QCOMPARE(combo.itemData(0).toInt(), -1);
  }
};

QTEST_MAIN(TstBCManagerPanel)
#include "tst_bc_manager_panel.moc"

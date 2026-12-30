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
    connect(&project, &Module::ProjectManager::projectReplaced, &combo,
            [&combo] { BCManagerPanel::populateAssignCombo(&combo); });
    QVERIFY(Module::loadProjectFile(QString::fromUtf8(VSAFT_EXAMPLES_DIR) + "/test1.vsp").ok());
    const auto& conditions = project.bcData().getAllBCs();
    QVERIFY(!conditions.empty());
    for (const auto& condition : conditions) QVERIFY(combo.findData(condition.getId()) >= 0);
    // No placeholder entry: the first item is a real BC and no item carries the -1 "remove" id.
    QCOMPARE(combo.findData(-1), -1);
    QCOMPARE(combo.itemData(0).toInt(), conditions.front().getId());
  }

  // A project with no BCs leaves the combo empty at -1, which keeps Assign BC disabled.
  void emptyProjectLeavesAssignComboUnselected() {
    Module::ProjectManager::instance().newProject();
    QComboBox combo;
    combo.addItem("stale", 7);
    BCManagerPanel::populateAssignCombo(&combo);
    QCOMPARE(combo.count(), 0);
    QCOMPARE(combo.currentIndex(), -1);
  }

  // Saved files and the BC list use these names; the status line uses the longer labels.
  void bcTypeNamesLabelsAndFieldsAreOneTable() {
    using Model::BCType;
    struct Row {
      BCType type;
      const char* name;
      const char* label;
      bool flow;
      bool transport;
      bool flowIsHead;
      bool transportIsFlux;
    };
    const Row rows[] = {
        {BCType::Head, "Head", "Head", true, false, true, false},
        {BCType::Flux, "Flux", "Flux", true, false, false, false},
        {BCType::Concentration, "Conc.", "Concentration", false, true, false, false},
        {BCType::ConcFlux, "Conc. Flux", "Concentration Flux", false, true, false, true},
        {BCType::HeadConc, "Head/Conc.", "Head & Concentration", true, true, true, false},
        {BCType::FluxConc, "Flux/Conc.", "Flux & Concentration", true, true, false, false},
    };
    for (const auto& row : rows) {
      QCOMPARE(Model::bcTypeToString(row.type), std::string(row.name));
      QCOMPARE(Model::stringToBCType(row.name), row.type);
      QCOMPARE(Model::bcTypeLabel(row.type), std::string(row.label));
      QCOMPARE(Model::bcTypeUsesFlow(row.type), row.flow);
      QCOMPARE(Model::bcTypeUsesTransport(row.type), row.transport);
      QCOMPARE(Model::bcTypeFlowIsHead(row.type), row.flowIsHead);
      QCOMPARE(Model::bcTypeTransportIsFlux(row.type), row.transportIsFlux);
    }
    QCOMPARE(Model::stringToBCType("nonsense"), BCType::Head);
    const auto bad = static_cast<BCType>(99);
    QCOMPARE(Model::bcTypeToString(bad), std::string("Unknown"));
    QCOMPARE(Model::bcTypeLabel(bad), std::string("Unknown"));
    QVERIFY(!Model::bcTypeUsesFlow(bad));
    QVERIFY(!Model::bcTypeUsesTransport(bad));
    QVERIFY(!Model::bcTypeFlowIsHead(bad));
    QVERIFY(!Model::bcTypeTransportIsFlux(bad));
  }

  // Flow-only needs flow values, transport-only needs transport values, combined needs either.
  void validityFollowsTheFieldsATypeUses() {
    using Model::BCType;
    for (const auto type : {BCType::Head, BCType::Flux, BCType::Concentration, BCType::ConcFlux, BCType::HeadConc,
                            BCType::FluxConc}) {
      Model::BoundaryCondition onlyFlow("bc", type), onlyTransport("bc", type);
      // Both definitions start with a default value at time 0, so empty the one that should not count.
      onlyFlow.getTransportBC().values.clear();
      onlyTransport.getFlowBC().values.clear();
      QCOMPARE(onlyFlow.isValid(), Model::bcTypeUsesFlow(type));
      QCOMPARE(onlyTransport.isValid(), Model::bcTypeUsesTransport(type));
    }
    // A value outside the enum uses no fields, so it is never valid.
    QCOMPARE(Model::bcTypeCount(), 6);
    Model::BoundaryCondition bad("bc", static_cast<BCType>(Model::bcTypeCount()));
    QVERIFY(!bad.isValid());
  }
};

QTEST_MAIN(TstBCManagerPanel)
#include "tst_bc_manager_panel.moc"

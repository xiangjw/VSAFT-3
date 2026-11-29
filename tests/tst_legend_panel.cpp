#include <QtTest/QtTest>
#include "LegendPanel.h"
#include "BoundaryConditionData.h"
#include "MaterialDefinition.h"
#include <QCheckBox>

// The viewport replaces its cached visibility with whatever the legend publishes, so the two
// can never disagree. Widgets only, no VTK.
class TstLegendPanel : public QObject {
    Q_OBJECT

    static std::vector<Model::BoundaryCondition> bcs(std::initializer_list<int> ids) {
        std::vector<Model::BoundaryCondition> list;
        for (const int id : ids) {
            Model::BoundaryCondition bc;
            bc.setId(id);
            bc.setName("bc" + std::to_string(id));
            list.push_back(bc);
        }
        return list;
    }

private slots:
    void rebuild_publishesCompleteMap_restoredBcIsChecked() {
        LegendPanel panel;
        QMap<int, bool> published;
        connect(&panel, &LegendPanel::boundaryVisibilityReset, this, [&](const QMap<int, bool>& s) { published = s; });

        panel.setBoundaryConditions(bcs({1, 2}), true);
        panel.setBCVisibilityStates({{1, false}, {2, true}});
        QCOMPARE(published, (QMap<int, bool>{{1, false}, {2, true}}));

        panel.setBoundaryConditions(bcs({2}), true); // delete BC 1
        QCOMPARE(published, (QMap<int, bool>{{2, true}}));

        panel.setBoundaryConditions(bcs({1, 2}), true); // undo: BC 1 returns checked, and the map says so
        QCOMPARE(published, (QMap<int, bool>{{1, true}, {2, true}}));
    }

    void projectSwitchRebuild_doesNotInheritHiddenBc() {
        LegendPanel panel;
        QMap<int, bool> published;
        connect(&panel, &LegendPanel::boundaryVisibilityReset, this, [&](const QMap<int, bool>& s) { published = s; });
        panel.setBoundaryConditions(bcs({1}), false);
        panel.setBCVisibilityStates({{1, false}});

        panel.setBoundaryConditions(bcs({1}), true); // same project: stays hidden
        QCOMPARE(published, (QMap<int, bool>{{1, false}}));

        panel.setBoundaryConditions(bcs({1}), false); // another project: all visible
        QCOMPARE(published, (QMap<int, bool>{{1, true}}));
        QVERIFY(panel.getBCVisibilityStates().value(1));
    }

    void showAll_followsRestoredBcStates() {
        LegendPanel panel;
        panel.setBoundaryConditions(bcs({1, 2}), false);
        QCheckBox* all = nullptr;
        for (auto* box : panel.findChildren<QCheckBox*>())
            if (box->accessibleName().contains("Boundary")) all = box;
        QVERIFY(all);
        panel.setBCVisibilityStates({{1, true}, {2, false}});
        QVERIFY(!all->isChecked());
        QCOMPARE(panel.getBCVisibilityStates(), (QMap<int, bool>{{1, true}, {2, false}}));
        panel.setBCVisibilityStates({{1, true}, {2, true}});
        QVERIFY(all->isChecked());
    }

    void showAll_followsRestoredMaterialStates() {
        LegendPanel panel;
        std::vector<Model::MaterialDefinition> mats;
        mats.emplace_back(1, "m1");
        mats.emplace_back(2, "m2");
        panel.setMaterials(mats, false);
        QCheckBox* all = nullptr;
        for (auto* box : panel.findChildren<QCheckBox*>())
            if (box->accessibleName().contains("Materials")) all = box;
        QVERIFY(all);
        panel.setMaterialVisibilityStates({{1, true}, {2, false}});
        QVERIFY(!all->isChecked());
        panel.setMaterialVisibilityStates({{1, true}, {2, true}});
        QVERIFY(all->isChecked());
    }
};

QTEST_MAIN(TstLegendPanel)
#include "tst_legend_panel.moc"

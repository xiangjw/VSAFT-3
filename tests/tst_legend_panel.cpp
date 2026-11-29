#include <QtTest/QtTest>
#include "LegendPanel.h"
#include "BoundaryConditionData.h"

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

        panel.setBoundaryConditions(bcs({1, 2}));
        panel.setBCVisibilityStates({{1, false}, {2, true}});
        QCOMPARE(published, (QMap<int, bool>{{1, false}, {2, true}}));

        panel.setBoundaryConditions(bcs({2})); // delete BC 1
        QCOMPARE(published, (QMap<int, bool>{{2, true}}));

        panel.setBoundaryConditions(bcs({1, 2})); // undo: BC 1 returns checked, and the map says so
        QCOMPARE(published, (QMap<int, bool>{{1, true}, {2, true}}));
    }
};

QTEST_MAIN(TstLegendPanel)
#include "tst_legend_panel.moc"

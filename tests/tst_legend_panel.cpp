#include <QtTest/QtTest>
#include "LegendPanel.h"
#include "BoundaryConditionData.h"
#include "MaterialDefinition.h"
#include <QCheckBox>
#include <QLabel>
#include <QLayout>
#include "WellLegendPanel.h"
#include "WellClassifier.h"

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

    // Each row's name and count are found by the row's saved key, and the rows sit in the legend's order.
    void wellLegend_rowsPairLabelWithCountInOrder() {
        using WellClassifier::Category;
        WellLegendPanel panel;
        panel.updateCounts({2, 3, 4, 5});  // notAssigned, pumping, monitoring, both
        const struct { Category category; int count; } rows[] = {
            {Category::Pumping, 3}, {Category::Monitoring, 4}, {Category::Both, 5}, {Category::NotAssigned, 2}};
        panel.resize(300, 400);
        panel.layout()->activate();
        int previousY = -1;
        for (const auto& row : rows) {
            const QString key = WellClassifier::visibilityKey(row.category);
            auto* name = panel.findChild<QLabel*>("legend-name-" + key);
            auto* count = panel.findChild<QLabel*>("legend-count-" + key);
            QVERIFY(name);
            QVERIFY(count);
            QCOMPARE(name->text(), WellClassifier::legendLabel(row.category));
            QCOMPARE(count->text(), QString("(%1)").arg(row.count));
            QVERIFY(name->y() > previousY);
            previousY = name->y();
        }
    }

    void wellLegend_visibilityStatesRoundTripWithoutSignals() {
        using WellClassifier::Category;
        WellLegendPanel panel;
        QSignalSpy spy(&panel, &WellLegendPanel::wellTypeVisibilityChanged);
        const QMap<QString, bool> want = {{WellClassifier::visibilityKey(Category::NotAssigned), false},
                                          {WellClassifier::visibilityKey(Category::Pumping), true},
                                          {WellClassifier::visibilityKey(Category::Monitoring), false},
                                          {WellClassifier::visibilityKey(Category::Both), true}};
        panel.setVisibilityStates(want);
        QCOMPARE(panel.getVisibilityStates(), want);
        QCOMPARE(spy.count(), 0);
        // Not every category is on, so "All" follows.
        QCheckBox* all = nullptr;
        for (auto* box : panel.findChildren<QCheckBox*>())
            if (box->text() == "All") all = box;
        QVERIFY(all);
        QVERIFY(!all->isChecked());
        panel.setVisibilityStates({{WellClassifier::visibilityKey(Category::NotAssigned), true},
                                   {WellClassifier::visibilityKey(Category::Monitoring), true}});
        QVERIFY(all->isChecked());
    }

    void wellLegend_toggleEmitsSavedKey() {
        WellLegendPanel panel;
        QSignalSpy spy(&panel, &WellLegendPanel::wellTypeVisibilityChanged);
        using WellClassifier::Category;
        panel.setVisibilityStates({{WellClassifier::visibilityKey(Category::Both), true}});  // no-op, must stay silent
        QCOMPARE(spy.count(), 0);
        for (const auto category : {Category::Pumping, Category::Monitoring, Category::Both, Category::NotAssigned}) {
            auto* box = panel.findChild<QCheckBox*>("legend-visible-" + WellClassifier::visibilityKey(category));
            QVERIFY(box);
            box->setChecked(false);
        }
        QStringList keys;
        for (const auto& args : spy) keys << args.at(0).toString();
        keys.sort();
        // Expected keys are literals, the independent record of what saved projects contain.
        QCOMPARE(keys, (QStringList{"Both", "Monitoring", "NotAssigned", "Pumping"}));
    }
};

QTEST_MAIN(TstLegendPanel)
#include "tst_legend_panel.moc"

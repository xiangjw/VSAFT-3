#include <QtTest/QtTest>
#include "MaterialLegendPanel.h"
#include "MaterialDefinition.h"

// Which rows stay checked when the material list is rebuilt. Widgets only, no VTK.
class TstMaterialLegend : public QObject {
    Q_OBJECT

    static std::vector<Model::MaterialDefinition> materials(std::initializer_list<int> ids) {
        std::vector<Model::MaterialDefinition> list;
        for (const int id : ids) list.emplace_back(id, "m" + std::to_string(id));
        return list;
    }

private slots:
    void edit_keepsHiddenMaterialsHidden() {
        MaterialLegendPanel panel;
        panel.setMaterials(materials({0, 1, 2}), false);
        panel.setVisibilityStates({{1, false}, {2, true}});

        panel.setMaterials(materials({0, 1, 2, 3}), true); // add an unrelated material
        QCOMPARE(panel.getVisibilityStates(), (QMap<int, bool>{{1, false}, {2, true}, {3, true}}));

        panel.setMaterials(materials({0, 1, 3}), true); // remove one: the rest keep their state
        QCOMPARE(panel.getVisibilityStates(), (QMap<int, bool>{{1, false}, {3, true}}));
    }

    void newOrLoadedProject_startsAllVisible() {
        MaterialLegendPanel panel;
        panel.setMaterials(materials({0, 1, 2}), false);
        panel.setVisibilityStates({{1, false}});

        panel.setMaterials(materials({0, 1, 2}), false); // new project reuses ids 1, 2
        QCOMPARE(panel.getVisibilityStates(), (QMap<int, bool>{{1, true}, {2, true}}));
    }
};

QTEST_MAIN(TstMaterialLegend)
#include "tst_material_legend.moc"

#include <QtTest/QtTest>
#include <vtkCellData.h>
#include <vtkIntArray.h>
#include <vtkLookupTable.h>
#include <vtkUnstructuredGrid.h>
#include "GridBuilder.h"
#include "GridColoring.h"
#include "GridData.h"

class TstGridColoring : public QObject {
    Q_OBJECT
private slots:
    void propertyRefreshKeepsCustomScale() {
        Model::GridData data;
        data.initialize(1, 1, 1, 1.0, 1.0, 1.0);
        auto grid = Model::GridBuilder::BuildStructuredHexGrid(1, 1, 1, 1.0, 1.0, 1.0);
        auto ids = vtkSmartPointer<vtkIntArray>::New();
        ids->SetName("MaterialId");
        ids->InsertNextValue(1);
        grid->GetCellData()->AddArray(ids);
        GridColoring coloring;
        GridColoring::Scene scene;
        scene.grid = grid;
        const auto property = Model::HydroProperty::Kx;
        GridColoring::ensurePropertyArrays(grid, data);
        coloring.setCustomRange(scene, property, 0.000001, 0.1, true);
        coloring.refreshPropertyArrays(grid, data);
        QVERIFY(coloring.applyProperty(scene, data, property, property));
        QCOMPARE(coloring.rangeMin(), 0.000001);
        QCOMPARE(coloring.rangeMax(), 0.1);
        QCOMPARE(vtkLookupTable::SafeDownCast(coloring.legend()->GetLookupTable())->GetScale(), VTK_SCALE_LOG10);
        coloring.resetCustomScale();
        QVERIFY(coloring.applyProperty(scene, data, property, property));
        QCOMPARE(vtkLookupTable::SafeDownCast(coloring.legend()->GetLookupTable())->GetScale(), VTK_SCALE_LINEAR);
    }
};
QTEST_APPLESS_MAIN(TstGridColoring)
#include "tst_grid_coloring.moc"

#include <QtTest/QtTest>
#include <vtkCallbackCommand.h>
#include <vtkCellData.h>
#include <vtkIntArray.h>
#include <vtkLookupTable.h>
#include <vtkDataSetMapper.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkUnsignedCharArray.h>
#include <vtkUnstructuredGrid.h>
#include "GridBuilder.h"
#include "GridColoring.h"
#include "GridData.h"
#include "GridRenderer.h"
#include "MaterialData.h"

class TstGridColoring : public QObject {
    Q_OBJECT
private slots:
    void filteredPropertySwitchReusesSurface() {
        Model::GridData data;
        data.initialize(4, 4, 4, 1.0, 1.0, 1.0);
        auto grid = Model::GridBuilder::BuildStructuredHexGrid(4, 4, 4, 1.0, 1.0, 1.0);
        vtkNew<vtkIntArray> ids;
        ids->SetName("MaterialId");
        ids->SetNumberOfTuples(grid->GetNumberOfCells());
        ids->FillValue(1);
        grid->GetCellData()->AddArray(ids);
        GridColoring::ensurePropertyArrays(grid, data);
        vtkNew<vtkUnsignedCharArray> mask;
        mask->SetName("LayerVisibility");
        mask->SetNumberOfTuples(grid->GetNumberOfCells());
        for (vtkIdType i = 0; i < mask->GetNumberOfTuples(); ++i) mask->SetValue(i, i < 32);
        grid->GetCellData()->AddArray(mask);
        vtkNew<vtkRenderer> renderer;
        GridRenderer display;
        QVERIFY(display.rebuildWithVisibility(renderer, grid));
        GridColoring coloring;
        GridColoring::Scene scene{renderer, grid, display.surfaceActor(), display.volumeActor(), display.surfaceFilter()};
        QVERIFY(coloring.applyProperty(scene, data, Model::HydroProperty::Kx));

        int runs = 0;
        vtkNew<vtkCallbackCommand> cb;
        cb->SetClientData(&runs);
        cb->SetCallback([](vtkObject*, unsigned long, void* n, void*) { ++*static_cast<int*>(n); });
        scene.surfaceFilter->AddObserver(vtkCommand::StartEvent, cb);
        QVERIFY(coloring.applyProperty(scene, data, Model::HydroProperty::Ky));
        QCOMPARE(runs, 0);

        // A real value change must still reach the surface.
        grid->GetCellData()->GetArray("Ky")->SetComponent(0, 0, 123.0);
        grid->Modified();
        QVERIFY(coloring.applyProperty(scene, data, Model::HydroProperty::Ky));
        QCOMPARE(scene.surfaceFilter->GetOutput()->GetCellData()->GetArray("Ky")->GetRange()[1], 123.0);
    }

    void deletingUnusedMaterialKeepsSurfaceColors() {
        Model::MaterialData materials;
        const int unused = materials.addMaterial(Model::MaterialDefinition(0, "unused"));
        const int first = materials.addMaterial(Model::MaterialDefinition(0, "first"));
        const int second = materials.addMaterial(Model::MaterialDefinition(0, "second"));
        materials.assignMaterialToCell(0, first);
        materials.assignMaterialToCell(1, second);
        auto grid = Model::GridBuilder::BuildStructuredHexGrid(2, 1, 1, 1.0, 1.0, 1.0);
        auto renderer = vtkSmartPointer<vtkRenderer>::New();
        GridRenderer display;
        display.rebuild(renderer, grid);
        GridColoring coloring;
        GridColoring::Scene scene{renderer, grid, display.surfaceActor(), display.volumeActor(), display.surfaceFilter()};
        coloring.syncMaterials(scene, materials, materials.getAllMaterials());
        QVERIFY(materials.removeMaterial(unused));
        GridColoring::refreshMaterialIndex(grid, materials.getAllMaterials());
        grid->Modified();
        GridColoring::showMaterials(scene, materials.getAllMaterials());
        scene.surfaceFilter->Update();
        auto* surface = scene.surfaceFilter->GetOutput();
        auto* ids = surface->GetCellData()->GetArray("vtkOriginalCellIds");
        auto* indices = surface->GetCellData()->GetArray("MaterialIndex");
        QVERIFY(ids);
        QVERIFY(indices);
        for (vtkIdType face = 0; face < surface->GetNumberOfCells(); ++face)
            QCOMPARE(indices->GetComponent(face, 0), ids->GetComponent(face, 0));
    }

    // The one writer of the MaterialId array: creates it when missing, overwrites it, 0 for unassigned cells.
    void syncMaterialIdsIsTheSingleWriterOfMaterialId() {
        Model::MaterialData materials;
        const int first = materials.addMaterial(Model::MaterialDefinition(0, "first"));
        materials.assignMaterialToCell(1, first);
        auto grid = Model::GridBuilder::BuildStructuredHexGrid(3, 1, 1, 1.0, 1.0, 1.0);
        grid->GetCellData()->RemoveArray("MaterialId");
        GridColoring::syncMaterialIds(grid, materials);
        auto* ids = vtkIntArray::SafeDownCast(grid->GetCellData()->GetArray("MaterialId"));
        QVERIFY(ids);
        QCOMPARE(ids->GetValue(0), 0);
        QCOMPARE(ids->GetValue(1), first);
        QCOMPARE(ids->GetValue(2), 0);
        materials.assignMaterialToCell(1, 0);
        GridColoring::syncMaterialIds(grid, materials);
        QCOMPARE(ids->GetValue(1), 0);
    }

    // A MaterialId array shorter than the grid is resized, never written past its end.
    void syncMaterialIdsResizesAShortArray() {
        Model::MaterialData materials;
        const int first = materials.addMaterial(Model::MaterialDefinition(0, "first"));
        materials.assignMaterialToCell(2, first);
        auto grid = Model::GridBuilder::BuildStructuredHexGrid(3, 1, 1, 1.0, 1.0, 1.0);
        grid->GetCellData()->RemoveArray("MaterialId");
        vtkNew<vtkIntArray> shortIds;
        shortIds->SetName("MaterialId");
        shortIds->SetNumberOfTuples(1);
        grid->GetCellData()->AddArray(shortIds);
        GridColoring::syncMaterialIds(grid, materials);
        auto* ids = vtkIntArray::SafeDownCast(grid->GetCellData()->GetArray("MaterialId"));
        QVERIFY(ids);
        QCOMPARE(ids->GetNumberOfTuples(), grid->GetNumberOfCells());
        QCOMPARE(ids->GetValue(0), 0);
        QCOMPARE(ids->GetValue(2), first);
    }

    void propertyRefreshKeepsCustomScale() {
        Model::GridData data;
        data.initialize(1, 1, 1, 1.0, 1.0, 1.0);
        auto grid = Model::GridBuilder::BuildStructuredHexGrid(1, 1, 1, 1.0, 1.0, 1.0);
        auto ids = vtkSmartPointer<vtkIntArray>::New();
        ids->SetName("MaterialId");
        ids->InsertNextValue(1);
        grid->GetCellData()->AddArray(ids);
        auto renderer = vtkSmartPointer<vtkRenderer>::New();
        GridRenderer display;
        display.rebuild(renderer, grid);
        GridColoring coloring;
        GridColoring::Scene scene{renderer, grid, display.surfaceActor(), display.volumeActor(), display.surfaceFilter()};
        auto* surfaceMapper = vtkPolyDataMapper::SafeDownCast(scene.surfaceActor->GetMapper());
        auto* volumeMapper = vtkDataSetMapper::SafeDownCast(scene.volumeActor->GetMapper());
        QVERIFY(surfaceMapper);
        QVERIFY(volumeMapper);
        const auto verifyScale = [&](const char* array, int scale) {
            QCOMPARE(QString(surfaceMapper->GetArrayName()), QString(array));
            QCOMPARE(QString(volumeMapper->GetArrayName()), QString(array));
            auto* lookup = vtkLookupTable::SafeDownCast(coloring.legend()->GetLookupTable());
            QVERIFY(lookup);
            QCOMPARE(surfaceMapper->GetLookupTable(), coloring.legend()->GetLookupTable());
            QCOMPARE(volumeMapper->GetLookupTable(), coloring.legend()->GetLookupTable());
            QCOMPARE(lookup->GetScale(), scale);
            QCOMPARE(QString(coloring.legend()->GetTitle()),
                     QString::fromStdString(Model::getHydroPropertyDisplayName(
                         QString(array) == "Kx" ? Model::HydroProperty::Kx : Model::HydroProperty::Ky)));
        };
        const auto property = Model::HydroProperty::Kx;
        GridColoring::ensurePropertyArrays(grid, data);
        coloring.setCustomRange(scene, property, 0.000001, 0.1, true);
        coloring.refreshPropertyArrays(grid, data);
        QVERIFY(coloring.applyProperty(scene, data, property));
        QCOMPARE(coloring.rangeMin(), 0.000001);
        QCOMPARE(coloring.rangeMax(), 0.1);
        verifyScale("Kx", VTK_SCALE_LOG10);
        const auto other = Model::HydroProperty::Ky;
        QVERIFY(coloring.applyProperty(scene, data, other));
        verifyScale("Ky", VTK_SCALE_LINEAR);
        QVERIFY(coloring.applyProperty(scene, data, property));
        verifyScale("Kx", VTK_SCALE_LINEAR);
    }
};
QTEST_APPLESS_MAIN(TstGridColoring)
#include "tst_grid_coloring.moc"

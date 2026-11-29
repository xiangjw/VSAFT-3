#include <QtTest/QtTest>
#include "VTKView.h"
#include "GridData.h"
#include "ProjectManager.h"

class TstVtkView : public QObject {
  Q_OBJECT
private slots:
  void buildingViewPreservesProjectGridAndProperties() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    project.setCellProperty(1, Model::HydroProperty::Kx, 0.125);
    auto* originalGrid = project.gridData().grid();
    QVERIFY(originalGrid);

    VTKView view(nullptr);
    view.buildGrid();

    QCOMPARE(project.gridData().grid(), originalGrid);
    QCOMPARE(project.getCellProperty(1, Model::HydroProperty::Kx), 0.125);
    QCOMPARE(view.maxLayerCount(), 1);
  }
};

QTEST_MAIN(TstVtkView)
#include "tst_vtk_view.moc"

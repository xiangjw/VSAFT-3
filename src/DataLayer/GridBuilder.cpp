
#include "DataLayer/GridBuilder.h" 
#include <vtkUnstructuredGrid.h>
#include <vtkPoints.h>
#include <vtkHexahedron.h>
#include <vtkCellArray.h>
#include <vtkIntArray.h>
#include <vtkPointData.h>
#include <vtkCellData.h>
#include <vtkSmartPointer.h>

vtkSmartPointer<vtkUnstructuredGrid>
GridBuilder::BuildStructuredHexGrid(int nx, int ny, int nz, double dx, double dy, double dz) {
    auto ug = vtkSmartPointer<vtkUnstructuredGrid>::New();
    auto pts = vtkSmartPointer<vtkPoints>::New();
    pts->SetDataType(VTK_DOUBLE);

    const int px = nx + 1, py = ny + 1, pz = nz + 1;
    const vtkIdType nPoints = static_cast<vtkIdType>(px) * py * pz;
    pts->SetNumberOfPoints(nPoints);
    auto idx = [px, py](int i, int j, int k) -> vtkIdType {
      return static_cast<vtkIdType>(k * px * py + j * px + i);
    };
    for (int k = 0; k < pz; ++k)
        for (int j = 0; j < py; ++j)
            for (int i = 0; i < px; ++i)
                pts->SetPoint(idx(i,j,k), i*dx, j*dy, k*dz);

    ug->SetPoints(pts);

    for (int k = 0; k < nz; ++k)
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i) {
                vtkIdType p0 = idx(i,   j,   k);
                vtkIdType p1 = idx(i+1, j,   k);
                vtkIdType p2 = idx(i+1, j+1, k);
                vtkIdType p3 = idx(i,   j+1, k);
                vtkIdType p4 = idx(i,   j,   k+1);
                vtkIdType p5 = idx(i+1, j,   k+1);
                vtkIdType p6 = idx(i+1, j+1, k+1);
                vtkIdType p7 = idx(i,   j+1, k+1);

                auto hex = vtkSmartPointer<vtkHexahedron>::New();
                hex->GetPointIds()->SetId(0, p0);
                hex->GetPointIds()->SetId(1, p1);
                hex->GetPointIds()->SetId(2, p2);
                hex->GetPointIds()->SetId(3, p3);
                hex->GetPointIds()->SetId(4, p4);
                hex->GetPointIds()->SetId(5, p5);
                hex->GetPointIds()->SetId(6, p6);
                hex->GetPointIds()->SetId(7, p7);

                ug->InsertNextCell(hex->GetCellType(), hex->GetPointIds());
            }

    // Structured indices (helpful for teaching & layer selection)
    auto I = vtkSmartPointer<vtkIntArray>::New(); I->SetName("I");
    auto J = vtkSmartPointer<vtkIntArray>::New(); J->SetName("J");
    auto K = vtkSmartPointer<vtkIntArray>::New(); K->SetName("K");
    vtkIdType cid = 0;
    I->SetNumberOfTuples(ug->GetNumberOfCells());
    J->SetNumberOfTuples(ug->GetNumberOfCells());
    K->SetNumberOfTuples(ug->GetNumberOfCells());
    for (int kk=0; kk<nz; ++kk)
      for (int jj=0; jj<ny; ++jj)
        for (int ii=0; ii<nx; ++ii, ++cid) {
            I->SetValue(cid, ii); J->SetValue(cid, jj); K->SetValue(cid, kk);
        }
    ug->GetCellData()->AddArray(I);
    ug->GetCellData()->AddArray(J);
    ug->GetCellData()->AddArray(K);

    return ug;
}

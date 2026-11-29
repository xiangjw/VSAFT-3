#include "Overlays.h"

#include <QDebug>
#include <algorithm>
#include <array>
#include <vtkCellArray.h>
#include <vtkCellData.h>
#include <vtkDataSet.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkExtractSelection.h>
#include <vtkGlyph3D.h>
#include <vtkIdTypeArray.h>
#include <vtkLine.h>
#include <vtkNew.h>
#include <vtkPointData.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyDataMapper2D.h>
#include <vtkProperty.h>
#include <vtkProperty2D.h>
#include <vtkRenderer.h>
#include <vtkSelection.h>
#include <vtkSelectionNode.h>
#include <vtkSphereSource.h>
#include <vtkUnsignedCharArray.h>
#include <vtkUnstructuredGrid.h>

namespace {
double maxDimension(vtkDataSet* grid) {
  double bounds[6];
  grid->GetBounds(bounds);
  return std::max({bounds[1] - bounds[0], bounds[3] - bounds[2], bounds[5] - bounds[4]});
}
}  // namespace

void Overlays::setCells(vtkRenderer* renderer, vtkDataSet* grid, const std::unordered_set<long>& cells) {
  if (cells_) {
    renderer->RemoveActor(cells_);
    cells_ = nullptr;
  }

  if (cells.empty() || !grid) return;

  vtkNew<vtkIdTypeArray> ids;
  for (const long id : cells) ids->InsertNextValue(id);

  vtkNew<vtkSelectionNode> selNode;
  selNode->SetFieldType(vtkSelectionNode::CELL);
  selNode->SetContentType(vtkSelectionNode::INDICES);
  selNode->SetSelectionList(ids);

  vtkNew<vtkSelection> sel;
  sel->AddNode(selNode);

  vtkNew<vtkExtractSelection> extract;
  extract->SetInputData(0, grid);
  extract->SetInputData(1, sel);
  extract->Update();

  // Exterior faces of the selected cells
  auto subset = vtkUnstructuredGrid::SafeDownCast(extract->GetOutput());
  vtkNew<vtkDataSetSurfaceFilter> surfaceFilter;
  surfaceFilter->SetInputData(subset);
  surfaceFilter->Update();

  vtkNew<vtkPolyDataMapper> mapper;
  mapper->SetInputConnection(surfaceFilter->GetOutputPort());
  mapper->SetScalarVisibility(false);
  // Polygon offset so the overlay draws on top of the grid
  mapper->SetResolveCoincidentTopologyToPolygonOffset();
  mapper->SetRelativeCoincidentTopologyPolygonOffsetParameters(-1.0, -1.0);

  cells_ = vtkSmartPointer<vtkActor>::New();
  cells_->SetMapper(mapper);
  auto* prop = cells_->GetProperty();
  prop->SetRepresentationToSurface();
  prop->SetColor(1.0, 0.9, 0.2);  // yellow faces
  prop->SetOpacity(0.4);
  prop->SetEdgeVisibility(true);
  prop->SetEdgeColor(1.0, 0.5, 0.0);  // orange edges
  prop->SetLineWidth(2.5);
  prop->SetAmbient(0.8);
  prop->SetLineStipplePattern(0xFFFF);

  renderer->AddActor(cells_);
}

void Overlays::setNodes(vtkRenderer* renderer, vtkDataSet* grid, const std::unordered_set<long long>& nodes) {
  if (nodes_) {
    renderer->RemoveActor(nodes_);
    nodes_ = nullptr;
  }

  if (nodes.empty()) return;

  // Sphere radius is 1.5% of the largest grid dimension: visible but not too large
  const double sphereRadius = maxDimension(grid) * 0.015;

  auto points = vtkSmartPointer<vtkPoints>::New();
  for (const auto nodeId : nodes) {
    if (nodeId < 0 || nodeId >= grid->GetNumberOfPoints()) continue;  // stale id from a rebuilt grid
    double p[3];
    grid->GetPoint(nodeId, p);
    points->InsertNextPoint(p);
  }

  auto polyData = vtkSmartPointer<vtkPolyData>::New();
  polyData->SetPoints(points);

  auto sphereSource = vtkSmartPointer<vtkSphereSource>::New();
  sphereSource->SetRadius(sphereRadius);
  sphereSource->SetPhiResolution(12);
  sphereSource->SetThetaResolution(12);

  auto glyph = vtkSmartPointer<vtkGlyph3D>::New();
  glyph->SetInputData(polyData);
  glyph->SetSourceConnection(sphereSource->GetOutputPort());
  glyph->ScalingOff();
  glyph->Update();

  auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  mapper->SetInputConnection(glyph->GetOutputPort());

  nodes_ = vtkSmartPointer<vtkActor>::New();
  nodes_->SetMapper(mapper);
  nodes_->GetProperty()->SetColor(1.0, 1.0, 0.0);  // yellow spheres
  nodes_->GetProperty()->SetOpacity(0.9);

  renderer->AddActor(nodes_);

  qDebug() << "Updated node overlay:" << nodes.size() << "nodes";
}

void Overlays::setBCNodes(vtkRenderer* renderer, vtkDataSet* grid, const std::map<long, int>* assignments,
                          const std::map<int, QColor>& colors, const std::map<int, bool>& visibility) {
  if (bcNodes_) {
    renderer->RemoveActor(bcNodes_);
    bcNodes_ = nullptr;
  }

  if (!assignments || assignments->empty()) return;

  const double bcSphereRadius = maxDimension(grid) * 0.013;
  constexpr std::array<unsigned char, 3> defaultColor = {176, 176, 176};

  auto points = vtkSmartPointer<vtkPoints>::New();
  auto pointColors = vtkSmartPointer<vtkUnsignedCharArray>::New();
  pointColors->SetNumberOfComponents(3);
  pointColors->SetName("Colors");

  int validNodeCount = 0;
  for (const auto& [nodeId, bcId] : *assignments) {
    const auto visIt = visibility.find(bcId);
    if (visIt != visibility.end() && !visIt->second) continue;  // hidden BC

    if (nodeId >= grid->GetNumberOfPoints()) {
      qDebug() << "Warning: Invalid node ID" << nodeId;
      continue;
    }

    double p[3];
    grid->GetPoint(nodeId, p);
    points->InsertNextPoint(p);

    const auto colorIt = colors.find(bcId);
    if (colorIt != colors.end()) {
      const std::array<unsigned char, 3> rgb = {static_cast<unsigned char>(colorIt->second.red()),
                                                static_cast<unsigned char>(colorIt->second.green()),
                                                static_cast<unsigned char>(colorIt->second.blue())};
      pointColors->InsertNextTypedTuple(rgb.data());
    } else {
      qDebug() << "Warning: No color found for BC ID" << bcId;
      pointColors->InsertNextTypedTuple(defaultColor.data());
    }
    validNodeCount++;
  }

  if (validNodeCount == 0) return;

  auto polyData = vtkSmartPointer<vtkPolyData>::New();
  polyData->SetPoints(points);
  polyData->GetPointData()->SetScalars(pointColors);

  auto sphereSource = vtkSmartPointer<vtkSphereSource>::New();
  sphereSource->SetRadius(bcSphereRadius);
  sphereSource->SetPhiResolution(10);
  sphereSource->SetThetaResolution(10);

  auto glyph = vtkSmartPointer<vtkGlyph3D>::New();
  glyph->SetInputData(polyData);
  glyph->SetSourceConnection(sphereSource->GetOutputPort());
  glyph->SetColorModeToColorByScalar();
  glyph->ScalingOff();
  glyph->Update();

  auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  mapper->SetInputConnection(glyph->GetOutputPort());
  mapper->SetScalarModeToUsePointData();
  mapper->ScalarVisibilityOn();

  bcNodes_ = vtkSmartPointer<vtkActor>::New();
  bcNodes_->SetMapper(mapper);
  bcNodes_->GetProperty()->SetAmbient(0.45);
  bcNodes_->GetProperty()->SetDiffuse(0.55);

  renderer->AddActor(bcNodes_);

  qDebug() << "Updated BC node overlay:" << validNodeCount
           << "visible nodes (total in stress:" << assignments->size() << ")";
}

void Overlays::setPolygon(vtkRenderer* renderer, const std::vector<SelectionController::Point>& polygon) {
  if (polygon_) {
    renderer->RemoveViewProp(polygon_);
    polygon_ = nullptr;
  }

  if (polygon.size() < 2) return;

  auto polyData = vtkSmartPointer<vtkPolyData>::New();
  auto points = vtkSmartPointer<vtkPoints>::New();
  auto lines = vtkSmartPointer<vtkCellArray>::New();

  for (size_t i = 0; i < polygon.size(); i++) {
    points->InsertNextPoint(polygon[i].x, polygon[i].y, 0);

    if (i > 0) {
      auto line = vtkSmartPointer<vtkLine>::New();
      line->GetPointIds()->SetId(0, i - 1);
      line->GetPointIds()->SetId(1, i);
      lines->InsertNextCell(line);
    }
  }

  polyData->SetPoints(points);
  polyData->SetLines(lines);

  auto mapper = vtkSmartPointer<vtkPolyDataMapper2D>::New();
  mapper->SetInputData(polyData);

  polygon_ = vtkSmartPointer<vtkActor2D>::New();
  polygon_->SetMapper(mapper);
  polygon_->GetProperty()->SetColor(1.0, 1.0, 0.0);  // yellow
  polygon_->GetProperty()->SetLineWidth(2.0);

  renderer->AddViewProp(polygon_);
}

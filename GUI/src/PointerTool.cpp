#include "PointerTool.h"

#include <QDebug>
#include <vtkActor.h>
#include <vtkMapper.h>

#include "Hover.h"
#include "Stress.h"

PointerTool::PointerTool(PickingService& picking, SelectionController& picks) : picking_(picking), picks_(picks) {}

void PointerTool::enterNodeMode() {
  mode_ = SelectionMode::Node;
  picks_.clearPolygon();
}

void PointerTool::enterCellMode() {
  mode_ = SelectionMode::Cell;
  picks_.clearPolygon();
}

bool PointerTool::enterPolygonMode() {
  if (mode_ == SelectionMode::Node) {
    polygonSelectsNodes_ = true;
  } else if (mode_ == SelectionMode::Cell) {
    polygonSelectsNodes_ = false;
  } else {
    // No picking mode active - cannot use polygon
    qDebug() << "Polygon selection requires Node or Cell picking mode to be active first";
    return false;
  }

  mode_ = SelectionMode::Polygon;
  picks_.clearPolygon();
  qDebug() << "Polygon selection mode enabled (targets:" << (polygonSelectsNodes_ ? "nodes" : "cells") << ")";
  return true;
}

PointerTool::Result PointerTool::leftPress(const int x, const int y, const Scene& scene) {
  switch (mode_) {
    case SelectionMode::Node: {
      if (!scene.surfaceOutput) return {};
      if (const auto hit = picking_.pickSurfaceNode(x, y, scene.surfaceActor, scene.surfaceOutput, scene.grid)) {
        qDebug() << (picks_.toggleNode(hit->id) ? "Node added:" : "Node removed:") << hit->id;
        qDebug() << "Total selected:" << picks_.nodes().size();
        return {Event::NodeToggled, hit->id, hit->pos};
      }
      return {};
    }

    case SelectionMode::Cell: {
      if (const auto hit = picking_.pickCell(x, y, scene.surfaceActor)) {
        const auto volCellId = PickingService::volumeCellOf(scene.surfaceOutput, hit->id);
        if (volCellId >= 0) {
          qDebug() << (picks_.toggleCell(volCellId) ? "Cell added:" : "Cell removed:") << volCellId;
          qDebug() << "Cell toggled:" << volCellId << "Total selected:" << picks_.cells().size();
          return {Event::CellToggled, volCellId, hit->pos};
        }
      }
      return {};
    }

    case SelectionMode::Polygon: {
      // Clicking near the first point closes the polygon
      if (picks_.closesPolygon(x, y)) return completePolygon(scene);
      picks_.addPoint(x, y);
      qDebug() << "Polygon point added:" << x << y << "Total:" << picks_.polygon().size();
      return {Event::PolygonPointAdded};
    }

    case SelectionMode::None:
      break;
  }
  return {};
}

PointerTool::Result PointerTool::rightPress() {
  if (mode_ != SelectionMode::Polygon || !picks_.drawing()) return {};

  picks_.removeLastPoint();
  qDebug() << "Last polygon point removed. Remaining:" << picks_.polygon().size();
  return {Event::PolygonPointRemoved};
}

PointerTool::Result PointerTool::doubleClick(const Scene& scene) {
  if (mode_ == SelectionMode::Polygon && picks_.polygon().size() >= 3) return completePolygon(scene);
  return {};
}

PointerTool::Result PointerTool::completePolygon(const Scene& scene) {
  if (picks_.polygon().size() < 3) {
    qDebug() << "Polygon needs at least 3 points";
    return {};
  }

  qDebug() << "Completing polygon selection with" << picks_.polygon().size() << "points...";

  if (polygonSelectsNodes_) {
    selectNodesInPolygon(scene);
  } else {
    selectCellsInPolygon(scene);
  }

  // Clean up the polygon and return to node or cell picking
  picks_.clearPolygon();
  mode_ = polygonSelectsNodes_ ? SelectionMode::Node : SelectionMode::Cell;
  return {Event::PolygonCompleted};
}

void PointerTool::selectNodesInPolygon(const Scene& scene) {
  if (!scene.grid || !scene.surfaceOutput || picks_.polygon().empty()) {
    qDebug() << "Cannot select nodes: grid or surface filter not ready";
    return;
  }

  const auto nodeIds = picking_.nodesInPolygon(picks_, scene.surfaceOutput, scene.view, scene.dims);
  for (const auto nodeId : nodeIds) picks_.addNode(nodeId);

  qDebug() << "Polygon selected" << nodeIds.size() << "nodes. Total:" << picks_.nodes().size();
}

void PointerTool::selectCellsInPolygon(const Scene& scene) {
  if (!scene.grid || picks_.polygon().empty()) return;

  const auto cellIds = picking_.cellsInPolygon(picks_, scene.grid, scene.view, scene.dims);
  for (const long cellId : cellIds) picks_.addCell(cellId);

  qDebug() << "Polygon selected" << cellIds.size() << "cells. Total:" << picks_.cells().size();
}

PointerTool::HoverTarget PointerTool::hoverAt(const int x, const int y, const Scene& scene,
                                              const Model::Stress* stress,
                                              const std::map<int, bool>& bcVisibility) {
  // BC nodes (the spheres): pick the glyph, then the closest assigned node
  if (scene.bcNodeActor && stress) {
    if (const auto picked = picking_.pickPoint(x, y, scene.bcNodeActor)) {
      if (const auto hit = Hover::closestBCNode(stress->nodeBCAssignments, scene.grid, picked->data(), bcVisibility)) {
        HoverTarget target{HoverTarget::Kind::BCNode, hit->nodeId, hit->bcId, {}};
        scene.grid->GetPoint(hit->nodeId, target.pos.data());
        return target;
      }
    }
  }

  // Volume cells, then surface cells mapped back to the volume
  if (const auto hit = picking_.pickCell(x, y, scene.volumeActor)) {
    // Under a layer filter the volume actor draws a compacted copy: map its cell ids back to the full grid
    auto* mapper = scene.volumeActor->GetMapper();
    auto* shown = mapper ? mapper->GetInput() : nullptr;
    return {HoverTarget::Kind::Cell, PickingService::volumeCellOf(shown, hit->id), -1, hit->pos};
  }
  if (const auto hit = picking_.pickCell(x, y, scene.surfaceActor)) {
    return {HoverTarget::Kind::Cell, PickingService::volumeCellOf(scene.surfaceOutput, hit->id), -1, hit->pos};
  }
  return {};
}
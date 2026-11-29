#pragma once

#include <limits>
#include <QMap>
#include <QByteArray>
#include <QString>
#include <QVector3D>
#include "Types.h"

class QDataStream;

/// The view block ("VSFV") that a .vsp project file stores after its project data.
/// Holds the view settings only; MainWindow gathers them from and applies them to the widgets.
struct ProjectViewState {
  qint32 viewDirection = static_cast<qint32>(ViewDirection::Top);
  qint32 minLayer = 1;
  qint32 maxLayer = std::numeric_limits<qint32>::max();  // no view block: clamps to the full layer range
  quint8 showEdges = 0;
  QVector3D camPos;
  QVector3D focalPt;
  QVector3D viewUp{0.0f, 0.0f, 1.0f};
  double camDistance = 1.0;
  QMap<int, bool> materialVisibility;
  QMap<int, bool> bcVisibility;
  QMap<QString, bool> wellTypeVisibility;

  /// Parses the view block Module::loadProjectFile returns. Keeps the defaults when it is empty or the magic is wrong.
  static ProjectViewState fromBytes(const QByteArray& bytes);

  /// Serializes the block; the inverse of fromBytes. Module::saveProjectFile stores it after the project data.
  QByteArray toBytes() const;
};

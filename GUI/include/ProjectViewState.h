#pragma once

#include <QMap>
#include <QString>
#include <QVector3D>
#include "Types.h"

class QDataStream;
class QFile;

/// The view block ("VSFV") that a .vsp project file stores after its project data.
/// Holds the view settings only; MainWindow gathers them from and applies them to the widgets.
struct ProjectViewState {
  qint32 viewDirection = static_cast<qint32>(ViewDirection::Top);
  qint32 minLayer = 1;
  qint32 maxLayer = 1;
  quint8 showEdges = 0;
  QVector3D camPos;
  QVector3D focalPt;
  QVector3D viewUp{0.0f, 0.0f, 1.0f};
  double camDistance = 1.0;
  QMap<int, bool> materialVisibility;
  QMap<int, bool> bcVisibility;
  QMap<QString, bool> wellTypeVisibility;

  /// Reads the block at offset. Keeps the defaults when offset is 0, the seek fails or the magic is wrong.
  static ProjectViewState readFrom(QDataStream& ds, QFile& file, quint64 offset);

  /// Writes the block at the current stream position.
  void writeTo(QDataStream& ds) const;
};

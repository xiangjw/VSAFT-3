#include "ProjectViewState.h"
#include <QDataStream>
#include <QFile>

namespace {
constexpr quint32 kViewStateMagic = 0x56534656; // "VSFV"
}

ProjectViewState ProjectViewState::readFrom(QDataStream& ds, QFile& file, const quint64 offset) {
  ProjectViewState state;
  if (offset == 0 || !file.seek(static_cast<qint64>(offset))) {
    return state;
  }

  quint32 magic;
  ds >> magic;
  if (magic != kViewStateMagic) {
    return state;
  }

  ds >> state.viewDirection >> state.minLayer >> state.maxLayer >> state.showEdges;
  ds >> state.camPos >> state.focalPt >> state.viewUp >> state.camDistance;
  if (!ds.atEnd()) {
    ds >> state.materialVisibility >> state.bcVisibility >> state.wellTypeVisibility;
  }
  return state;
}

void ProjectViewState::writeTo(QDataStream& ds) const {
  ds << kViewStateMagic;
  ds << viewDirection << minLayer << maxLayer << showEdges;
  ds << camPos << focalPt << viewUp << camDistance;
  ds << materialVisibility << bcVisibility << wellTypeVisibility;
}

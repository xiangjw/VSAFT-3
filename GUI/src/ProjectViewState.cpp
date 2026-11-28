#include "ProjectViewState.h"
#include <QDataStream>
#include <QIODevice>

namespace {
constexpr quint32 kViewStateMagic = 0x56534656; // "VSFV"
}

ProjectViewState ProjectViewState::fromBytes(const QByteArray& bytes) {
  ProjectViewState state;
  QDataStream ds(bytes);
  quint32 magic = 0;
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

QByteArray ProjectViewState::toBytes() const {
  QByteArray bytes;
  QDataStream ds(&bytes, QIODevice::WriteOnly);
  ds << kViewStateMagic;
  ds << viewDirection << minLayer << maxLayer << showEdges;
  ds << camPos << focalPt << viewUp << camDistance;
  ds << materialVisibility << bcVisibility << wellTypeVisibility;
  return bytes;
}

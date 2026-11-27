#include "ViewSettingsFile.h"
#include <QDataStream>

namespace {
constexpr quint32 kViewFileMagic = 0x56564957; // "VVIW" (VSAFT View)
constexpr quint16 kViewFileVersion = 1;
}

namespace ViewSettingsFile {

void write(QDataStream& out, const ProjectViewState& state) {
  out << kViewFileMagic << kViewFileVersion;
  out << state.viewDirection << state.minLayer << state.maxLayer;
  out << state.camPos << state.focalPt << state.viewUp << state.camDistance;
  out << (state.showEdges != 0);
  out << state.materialVisibility << state.bcVisibility << state.wellTypeVisibility;
}

bool read(QDataStream& in, ProjectViewState& state) {
  quint32 magic;
  quint16 version;
  in >> magic >> version;
  if (magic != kViewFileMagic) {
    return false;
  }

  in >> state.viewDirection >> state.minLayer >> state.maxLayer;
  in >> state.camPos >> state.focalPt >> state.viewUp >> state.camDistance;
  bool showCellBoundaries = false;
  in >> showCellBoundaries;
  state.showEdges = showCellBoundaries ? 1 : 0;
  if (!in.atEnd()) {
    in >> state.materialVisibility >> state.bcVisibility >> state.wellTypeVisibility;
  }
  return true;
}

} // namespace ViewSettingsFile

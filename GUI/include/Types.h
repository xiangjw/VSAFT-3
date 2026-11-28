#pragma once

#include <QColor>

// ========== Enumerations ==========

enum class SelectionMode {
  None,
  Cell,
  Node,
  Polygon
};

enum class Axis {
  X, Y, Z
};

enum class ViewDirection {
  Top,
  Bottom,
  Front,
  Back,
  Left,
  Right
};

// ModelSettings and SimulationType are now defined in Model/include/ModelSettings.h

// ========== Color Utilities ==========

namespace ColorUtils {

// Step around the hue wheel so adjacent defaults are easy to tell apart.
inline QColor materialColor(const int index) {
  return QColor::fromHsv((355 + 137 * (index % 360)) % 360, 82, 222).toRgb();
}

inline QColor boundaryColor(const int index) {
  if (index == 0) return QColor("#5485c6");
  if (index == 1) return QColor("#d99a49");
  return QColor::fromHsv((220 + 137 * (index % 360)) % 360, 130, 212).toRgb();
}

// Legacy defaults are remapped at display time so they stay intact on disk.
inline QColor boundaryDisplayColor(const QColor& color) {
  if (color == QColor(Qt::blue)) return boundaryColor(0);
  if (color == QColor(64, 255, 0)) return boundaryColor(1);
  return color;
}

// Remap legacy material defaults for display without changing project colors.
inline QColor materialDisplayColor(const int id, const QColor& color) {
  if (id == 1 && color == QColor(Qt::red)) return materialColor(0);
  if (id != 0 && color == QColor(64, 255, 0)) return materialColor(1);
  return color;
}

} // namespace ColorUtils

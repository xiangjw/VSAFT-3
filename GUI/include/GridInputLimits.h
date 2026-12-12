#pragma once

#include <QDoubleSpinBox>
#include <QSpinBox>

namespace GridInputLimits {

enum class Axis { X, Y, Z };

inline void configureCount(QSpinBox* control, Axis axis) {
  control->setRange(1, axis == Axis::Z ? 200 : 500);
}

inline void configureSpacing(QDoubleSpinBox* control) {
  control->setDecimals(3);
  control->setRange(0.001, 1e6);
}

}

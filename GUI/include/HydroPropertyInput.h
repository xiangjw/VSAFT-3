#pragma once

#include "HydroProperties.h"
#include <QDoubleSpinBox>

namespace HydroPropertyInput {

// Gives a spin box the property's editing range and decimals from the Model catalogue.
inline void configure(QDoubleSpinBox* control, const Model::HydroProperty property) {
  const auto range = Model::hydroPropertyRange(property);
  control->setRange(range.minValue, range.maxValue);
  control->setDecimals(range.decimals);
}

}

#pragma once

#include "GridData.h"
#include "MaterialData.h"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <vector>

namespace Module {

inline bool sameProperty(const Model::RandomValue& a, const Model::RandomValue& b) {
  const auto bits = [](double value) { return std::bit_cast<std::uint64_t>(value); };
  return a.isRandom == b.isRandom && bits(a.mean) == bits(b.mean) && bits(a.variance) == bits(b.variance) &&
         a.seed == b.seed && a.covarianceType == b.covarianceType && a.property == b.property &&
         bits(a.correlationScaleX) == bits(b.correlationScaleX) &&
         bits(a.correlationScaleY) == bits(b.correlationScaleY) &&
         bits(a.correlationScaleZ) == bits(b.correlationScaleZ);
}

class BaseCellMap {
public:
  explicit BaseCellMap(const std::vector<unsigned char> refinement[3]) {
    for (int axis = 0; axis < 3; ++axis) {
      if (refinement[axis].empty()) return;
    }
    for (int axis = 0; axis < 3; ++axis) {
      for (size_t layer = 0; layer < refinement[axis].size(); ++layer) {
        const int level = std::max<int>(1, refinement[axis][layer]);
        identity_ = identity_ && level == 1;
        base_[axis].insert(base_[axis].end(), level, static_cast<long>(layer));
      }
      baseCount_[axis] = static_cast<long>(refinement[axis].size());
    }
  }

  long operator()(const long cellId) const {
    if (identity_) return cellId;
    const long nx = static_cast<long>(base_[0].size());
    const long ny = static_cast<long>(base_[1].size());
    return base_[0][cellId % nx] +
           baseCount_[0] * (base_[1][cellId / nx % ny] + baseCount_[1] * base_[2][cellId / nx / ny]);
  }

private:
  bool identity_{true};
  std::vector<long> base_[3];
  long baseCount_[3]{};
};

inline void refreshAssignedCellProperties(Model::HydroPropertySet& properties, const Model::MaterialData& materials,
                                          const int sampleId, const int materialId, const bool inverse) {
  if (materialId != 0) {
    properties = materials.getCellProperties(sampleId, materialId, inverse);
  }
}

inline Model::CellPropertyMask cellPropertiesToRestore(const Model::HydroPropertySet& saved,
                                                       Model::CellPropertyMask mask,
                                                       const Model::MaterialData& materials, const int sampleId,
                                                       const int materialId, const bool inverse) {
  if (materialId == 0) {
    return mask.set();
  }
  const auto baseline = materials.getCellProperties(sampleId, materialId, inverse);
  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    const auto& actual = saved.properties[i];
    const auto& expected = baseline.properties[i];
    // The legacy comparison treats even a bit-identical NaN mean as a manual value.
    mask[i] = mask[i] || actual.mean != expected.mean || !sameProperty(actual, expected);
  }
  return mask;
}

inline void restoreSavedCellProperties(Model::HydroPropertySet& properties, const Model::HydroPropertySet& saved,
                                       const Model::CellPropertyMask& mask) {
  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    if (mask[i]) {
      properties.properties[i] = saved.properties[i];
    }
  }
}

} // namespace Module

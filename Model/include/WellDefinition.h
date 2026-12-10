#pragma once

#include "ModelExport.h"
#include <string>

namespace Model {

/**
 * @brief Well definition - physical location and name only
 * 
 * Represents a physical well location in the model.
 * Well usage (pumping/monitoring/injection) is defined per stress period
 * in WellStressAssignment.
 */
class MODEL_EXPORT WellDefinition {
public:
  WellDefinition() = default;
  ~WellDefinition() = default;

  WellDefinition(const WellDefinition&) = default;
  WellDefinition& operator=(const WellDefinition&) = default;
  WellDefinition(WellDefinition&&) noexcept = default;
  WellDefinition& operator=(WellDefinition&&) noexcept = default;

  // Getters
  int id() const { return id_; }
  const std::string& name() const { return name_; }
  double x() const { return x_; }
  double y() const { return y_; }
  double z() const { return z_; } // Elevation

  // Setters
  void setId(const int id) { id_ = id; }
  void setName(const std::string& name) { name_ = name; }
  void setX(const double x) { x_ = x; }
  void setY(const double y) { y_ = y; }
  void setZ(const double z) { z_ = z; }

  // Validation
  bool operator==(const WellDefinition&) const = default;

  bool isValid() const;
  std::string validationMessage() const;

private:
  int id_{0};
  std::string name_;

  // Location (x, y, z where z is elevation)
  double x_{0.0};
  double y_{0.0};
  double z_{0.0};
};

} // namespace Model
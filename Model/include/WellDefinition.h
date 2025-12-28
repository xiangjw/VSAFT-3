#pragma once

#include "ModelExport.h"
#include <string>

namespace Model {

/**
 * @brief Well type enumeration
 * Only Pumping and Monitoring types are used
 */
enum class WellType {
    Pumping = 0,
    Monitoring = 1
};

/**
 * @brief Convert well type to string
 */
MODEL_EXPORT std::string wellTypeToString(WellType type);

/**
 * @brief Well definition - physical properties only
 * 
 * Stores the physical characteristics of a well (location, name, etc.)
 * Does NOT store pumping rates or monitoring data - those are in Stress
 */
class MODEL_EXPORT WellDefinition {
public:
    WellDefinition();
    ~WellDefinition() = default;
    
    WellDefinition(const WellDefinition&) = default;
    WellDefinition& operator=(const WellDefinition&) = default;
    WellDefinition(WellDefinition&&) noexcept = default;
    WellDefinition& operator=(WellDefinition&&) noexcept = default;

    // Well identification
    int id{0};
    std::string name;
    WellType type{WellType::Pumping};
    
    // Location
    double x{0.0};
    double y{0.0};
    double bottomZ{0.0};  // Bottom elevation
    
    // Properties
    std::string description;
    bool active{true};
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;
};

} // namespace Model
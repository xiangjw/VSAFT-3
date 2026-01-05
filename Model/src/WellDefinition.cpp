#include "WellDefinition.h"
#include <cmath>

namespace Model {

bool WellDefinition::isValid() const {
    // Check for valid coordinates
    if (std::isnan(x_) || std::isinf(x_)) return false;
    if (std::isnan(y_) || std::isinf(y_)) return false;
    if (std::isnan(z_) || std::isinf(z_)) return false;
    
    return true;
}

std::string WellDefinition::validationMessage() const {
    if (std::isnan(x_) || std::isinf(x_)) return "Invalid X coordinate";
    if (std::isnan(y_) || std::isinf(y_)) return "Invalid Y coordinate";
    if (std::isnan(z_) || std::isinf(z_)) return "Invalid Z coordinate (elevation)";
    
    return "Valid";
}

} // namespace Model
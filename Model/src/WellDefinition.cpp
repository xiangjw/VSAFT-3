#include "WellDefinition.h"

namespace Model {

std::string wellTypeToString(WellType type) {
    switch (type) {
        case WellType::Pumping: return "Pumping";
        case WellType::Monitoring: return "Monitoring";
        default: return "Unknown";
    }
}

WellDefinition::WellDefinition() = default;

bool WellDefinition::isValid() const {
    if (name.empty()) {
        return false;
    }
    
    return true;
}

std::string WellDefinition::validationMessage() const {
    if (name.empty()) {
        return "Well name cannot be empty";
    }
    
    return "Valid";
}

} // namespace Model
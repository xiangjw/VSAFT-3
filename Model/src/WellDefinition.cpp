#include "WellDefinition.h"
#include <cmath>
#include <algorithm>

namespace Model {

WellDefinition::WellDefinition() = default;

double WellDefinition::getPumpingRateAtTime(double time) const {
    return interpolateTimeSeries(pumpingRate, time);
}

double WellDefinition::getConcentrationAtTime(double time) const {
    return interpolateTimeSeries(concentration, time);
}

bool WellDefinition::isWithinDepth(double z) const {
    return z >= bottomZ && z <= topZ;
}

std::vector<long> WellDefinition::getAffectedNodes(
    int nx, int ny, int nz,
    double dx, double dy, double dz,
    double originX, double originY, double originZ) const {
    
    std::vector<long> nodes;
    
    // Find grid indices for well location
    int wellI = static_cast<int>((x - originX) / dx);
    int wellJ = static_cast<int>((y - originY) / dy);
    
    // Clamp to grid bounds
    wellI = std::clamp(wellI, 0, nx - 1);
    wellJ = std::clamp(wellJ, 0, ny - 1);
    
    // Find affected vertical layers
    for (int k = 0; k < nz; ++k) {
        double nodeZ = originZ + k * dz;
        
        if (isWithinDepth(nodeZ)) {
            long nodeId = wellI + wellJ * (nx + 1) + k * (nx + 1) * (ny + 1);
            nodes.push_back(nodeId);
        }
    }
    
    return nodes;
}

bool WellDefinition::isValid() const {
    // Check location
    if (std::isnan(x) || std::isinf(x)) return false;
    if (std::isnan(y) || std::isinf(y)) return false;
    if (std::isnan(topZ) || std::isinf(topZ)) return false;
    if (std::isnan(bottomZ) || std::isinf(bottomZ)) return false;
    
    // Top must be above bottom
    if (topZ <= bottomZ) return false;
    
    // Radius must be positive
    if (radius <= 0.0) return false;
    
    // Efficiency must be between 0 and 1
    if (efficiency < 0.0 || efficiency > 1.0) return false;
    
    // Check time series data
    for (const auto& [time, rate] : pumpingRate) {
        if (std::isnan(rate) || std::isinf(rate)) return false;
    }
    
    for (const auto& [time, conc] : concentration) {
        if (std::isnan(conc) || std::isinf(conc)) return false;
        if (conc < 0.0) return false;  // Concentration can't be negative
    }
    
    // Check screen intervals
    for (const auto& screen : screenIntervals) {
        if (screen.top <= screen.bottom) return false;
        if (screen.top > topZ || screen.bottom < bottomZ) return false;
    }
    
    return true;
}

std::string WellDefinition::validationMessage() const {
    if (!isValid()) {
        if (topZ <= bottomZ) return "Well top must be above bottom";
        if (radius <= 0.0) return "Well radius must be positive";
        if (efficiency < 0.0 || efficiency > 1.0) return "Efficiency must be between 0 and 1";
        
        for (const auto& [_, conc] : concentration) {
            if (conc < 0.0) return "Concentration cannot be negative";
        }
        
        return "Invalid well definition";
    }
    return "Valid";
}

std::string wellTypeToString(WellType type) {
    switch (type) {
        case WellType::Pumping: return "Pumping";
        case WellType::Injection: return "Injection";
        case WellType::Monitoring: return "Monitoring";
        case WellType::Recharge: return "Recharge";
        default: return "Unknown";
    }
}

WellType wellTypeFromString(const std::string& str) {
    if (str == "Pumping") return WellType::Pumping;
    if (str == "Injection") return WellType::Injection;
    if (str == "Monitoring") return WellType::Monitoring;
    if (str == "Recharge") return WellType::Recharge;
    return WellType::Monitoring;
}

double interpolateTimeSeries(const TimeSeriesData& data, double time) {
    if (data.empty()) return 0.0;
    
    // Before first time point
    if (time <= data.begin()->first) {
        return data.begin()->second;
    }
    
    // After last time point
    if (time >= data.rbegin()->first) {
        return data.rbegin()->second;
    }
    
    // Find bracketing points
    auto upper = data.upper_bound(time);
    auto lower = std::prev(upper);
    
    // Linear interpolation
    double t1 = lower->first;
    double v1 = lower->second;
    double t2 = upper->first;
    double v2 = upper->second;
    
    double fraction = (time - t1) / (t2 - t1);
    return v1 + fraction * (v2 - v1);
}

} // namespace Model
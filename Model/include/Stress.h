#pragma once

#include "ModelExport.h"
#include <map>
#include <string>

namespace Model {

/**
 * @brief Time series data for stress/well measurements
 * Maps time -> value
 */
using TimeSeriesData = std::map<double, double>;

/**
 * @brief Stress assignment - defines HOW a well is being used
 * 
 * Links to a WellDefinition (which has location, name, etc.)
 * and defines whether it's pumping, monitoring, or both,
 * along with the associated time series data.
 */
class MODEL_EXPORT Stress {
public:
    Stress();
    ~Stress();
    
    Stress(const Stress&);
    Stress& operator=(const Stress&);
    Stress(Stress&&) noexcept;
    Stress& operator=(Stress&&) noexcept;

    // Link to well definition
    int wellId() const { return wellId_; }
    void setWellId(int id) { wellId_ = id; }

    // Pumping well properties
    bool isPumping() const { return isPumping_; }
    void setPumping(bool pumping) { isPumping_ = pumping; }
    
    bool hasFlow() const { return hasFlow_; }
    void setHasFlow(bool enabled) { hasFlow_ = enabled; }
    
    bool hasSolute() const { return hasSolute_; }
    void setHasSolute(bool enabled) { hasSolute_ = enabled; }
    
    const TimeSeriesData& flowData() const { return flowData_; }
    void setFlowData(const TimeSeriesData& data) { flowData_ = data; }
    
    const TimeSeriesData& soluteData() const { return soluteData_; }
    void setSoluteData(const TimeSeriesData& data) { soluteData_ = data; }

    // Monitoring/Observation well properties
    bool isMonitoring() const { return isMonitoring_; }
    void setMonitoring(bool monitoring) { isMonitoring_ = monitoring; }
    
    bool hasHead() const { return hasHead_; }
    void setHasHead(bool enabled) { hasHead_ = enabled; }
    
    bool hasConcentration() const { return hasConcentration_; }
    void setHasConcentration(bool enabled) { hasConcentration_ = enabled; }
    
    bool hasMoisture() const { return hasMoisture_; }
    void setHasMoisture(bool enabled) { hasMoisture_ = enabled; }
    
    const TimeSeriesData& headData() const { return headData_; }
    void setHeadData(const TimeSeriesData& data) { headData_ = data; }
    
    const TimeSeriesData& concentrationData() const { return concentrationData_; }
    void setConcentrationData(const TimeSeriesData& data) { concentrationData_ = data; }
    
    const TimeSeriesData& moistureData() const { return moistureData_; }
    void setMoistureData(const TimeSeriesData& data) { moistureData_ = data; }

    // Active state
    bool isActive() const { return isPumping_ || isMonitoring_; }
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;

private:
    int wellId_{-1};  // References WellDefinition ID
    
    // Pumping well data
    bool isPumping_{false};
    bool hasFlow_{false};
    bool hasSolute_{false};
    TimeSeriesData flowData_;
    TimeSeriesData soluteData_;
    
    // Monitoring/Observation well data
    bool isMonitoring_{false};
    bool hasHead_{false};
    bool hasConcentration_{false};
    bool hasMoisture_{false};
    TimeSeriesData headData_;
    TimeSeriesData concentrationData_;
    TimeSeriesData moistureData_;
};

} // namespace Model
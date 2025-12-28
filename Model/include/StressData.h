#pragma once

#include "ModelExport.h"
#include "Stress.h"
#include <vector>
#include <unordered_map>
#include <string>

namespace Model {

/**
 * @brief Container for stress/well assignment management
 * Manages how wells are being used (pumping/monitoring with time series data)
 */
class MODEL_EXPORT StressData {
public:
    StressData();
    ~StressData() = default;

    // ========== Stress Assignment Management ==========
    
    // Add/update stress assignment for a well
    void setStressForWell(int wellId, const Stress& stress);
    
    // Get stress assignment for a well
    const Stress* getStressForWell(int wellId) const;
    Stress* getStressForWell(int wellId);
    
    // Remove stress assignment
    void removeStressForWell(int wellId);
    
    // Get all active stress assignments
    std::vector<const Stress*> getAllActiveStresses() const;
    
    // Get pumping stresses
    std::vector<const Stress*> getPumpingStresses() const;
    
    // Get monitoring stresses
    std::vector<const Stress*> getMonitoringStresses() const;
    
    // ========== Statistics ==========
    
    int getActiveStressCount() const;
    int getPumpingWellCount() const;
    int getMonitoringWellCount() const;
    
    // ========== Validation ==========
    
    bool isValid() const;
    std::string validationMessage() const;
    
    // ========== Clear ==========
    
    void clearAll();

private:
    // Map: wellId -> Stress assignment
    std::unordered_map<int, Stress> stresses_;
};

} // namespace Model
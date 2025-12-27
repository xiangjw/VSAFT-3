#pragma once

#include "ModelExport.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace Model {

class MODEL_EXPORT Stress {
public:
    Stress() = default;  // Simple struct - can use = default
    ~Stress() = default;

    int id{-1};
    std::string name{"Stress 1"};
    double duration{100.0};
    bool active{true};

    std::unordered_map<int, double> wellRates;

    void setWellRate(int wellId, double rate) { wellRates[wellId] = rate; }
    double getWellRate(int wellId) const;
    void removeWell(int wellId) { wellRates.erase(wellId); }
    bool hasWell(int wellId) const { return wellRates.contains(wellId); }
    
    int wellCount() const { return static_cast<int>(wellRates.size()); }
    int pumpingWellCount() const;
    int monitoringWellCount() const;

    bool isValid() const;
    std::string validationMessage() const;
};

class MODEL_EXPORT StressData {
public:
    StressData();  // DECLARED HERE - NO = default
    ~StressData() = default;

    int addStress(const Stress& stress);
    void updateStress(int stressId, const Stress& stress);
    void removeStress(int stressId);
    
    const Stress* getStress(int stressId) const;
    Stress* getStress(int stressId);
    
    const std::vector<Stress>& allStresses() const { return stresses_; }
    
    void moveStress(int stressId, int newPosition);
    
    int count() const { return static_cast<int>(stresses_.size()); }
    double totalDuration() const;
    
    void clear() { stresses_.clear(); nextId_ = 1; }

private:
    std::vector<Stress> stresses_;
    int nextId_{1};
    
    std::vector<Stress>::iterator find(int id);
    std::vector<Stress>::const_iterator find(int id) const;
};

} // namespace Model
#pragma once

#include "ModelExport.h"
#include <string>
#include <vector>

namespace Model {

/**
 * @brief Time stepping parameters for transient simulations
 * Pure data - no business logic
 */
class MODEL_EXPORT TimeStepData {
  // CHANGED: MODEL_API → MODEL_EXPORT
public:
  TimeStepData();
  TimeStepData(const TimeStepData&) = default;
  TimeStepData& operator=(const TimeStepData&) = default;
  TimeStepData(TimeStepData&&) noexcept = default;
  TimeStepData& operator=(TimeStepData&&) noexcept = default;
  ~TimeStepData() = default;

  // Time step parameters
  double initialTimeStep() const { return initialTimeStep_; }
  void setInitialTimeStep(const double value) { initialTimeStep_ = value; }

  double maximumTimeStep() const { return maximumTimeStep_; }
  void setMaximumTimeStep(const double value) { maximumTimeStep_ = value; }

  double timeStepMultiplier() const { return timeStepMultiplier_; }
  void setTimeStepMultiplier(const double value) { timeStepMultiplier_ = value; }

  double totalSimulationTime() const { return totalSimulationTime_; }
  void setTotalSimulationTime(const double value) { totalSimulationTime_ = value; }

  int reductionFactor() const { return reductionFactor_; }
  void setReductionFactor(const int value) { reductionFactor_ = value; }

  // Output times
  const std::vector<double>& outputTimes() const { return outputTimes_; }
  void setOutputTimes(const std::vector<double>& times) { outputTimes_ = times; }
  void addOutputTime(double time);
  void removeOutputTime(size_t index);
  void clearOutputTimes();

  // Validation
  bool isValid() const;
  std::string validationMessage() const;

  // Import/Export helpers
  struct SerializedData {
    double initialTimeStep;
    double maximumTimeStep;
    double timeStepMultiplier;
    double totalSimulationTime;
    int reductionFactor;
    std::vector<double> outputTimes;
  };

  SerializedData serialize() const;
  void deserialize(const SerializedData& data);
  bool exportToFile(const std::string& filepath, bool isTransient, std::string& errorMessage) const;

private:
  double initialTimeStep_{0.01}; // Initial time step (days)
  double maximumTimeStep_{5.0}; // Maximum time step (days)
  double timeStepMultiplier_{1.01}; // Time step multiplier
  double totalSimulationTime_{100.0}; // Total simulation time (days)
  int reductionFactor_{6}; // Time step reduction factor
  std::vector<double> outputTimes_; // Specific output times
};

} // namespace Model

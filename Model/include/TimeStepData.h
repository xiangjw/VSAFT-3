#pragma once

#include "ModelExport.h"
#include <cmath>
#include <optional>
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
  /// The solver's check_input accepts an output time in [initial time step, total simulation time]; not NaN or inf.
  bool isOutputTimeInRange(const double time) const {
    return std::isfinite(time) && time >= initialTimeStep_ && time <= totalSimulationTime_;
  }

  // Output control: which times the solver writes results for (timkod in time.dat).
  enum class OutputMode { FinalTime, Interval, UserSpecified };
  static constexpr double DefaultOutputInterval = 10.0;
  static constexpr double MaxOutputCount = 100000; // the solver's printout-time table (Mxprnt)
  /// Until a mode is chosen, a project that holds output times exports them (as it did before the mode existed).
  OutputMode outputMode() const {
    return outputMode_.value_or(outputTimes_.empty() ? OutputMode::FinalTime : OutputMode::UserSpecified);
  }
  bool hasChosenOutputMode() const { return outputMode_.has_value(); }
  void setOutputMode(const OutputMode mode) { outputMode_ = mode; }
  double outputInterval() const { return outputInterval_; }
  void setOutputInterval(const double value) { outputInterval_ = value; }

  // The one set of upper limits: baseTimeSteppingMessage enforces them and the Settings spin boxes use them.
  static constexpr double kMaxTimeStep = 99999.0;       // initial and maximum step
  static constexpr double kMaxMultiplier = 10.0;
  static constexpr double kMaxTotalTime = 999999.0;
  static constexpr int kMaxReductionFactor = 100;

  bool operator==(const TimeStepData&) const = default;

  // Validation
  bool isValid() const;
  std::string validationMessage() const;
  /// Empty when the base time.dat settings are valid, independent of Output Control.
  std::string baseTimeSteppingMessage() const;
  /// Empty when the chosen output mode can reach the solver.
  std::string outputControlMessage() const;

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
  bool exportToFile(const std::string& filepath, bool usesTimeFile, bool usesOutputControl,
                    std::string& errorMessage) const;

private:
  double initialTimeStep_{0.01}; // Initial time step (days)
  double maximumTimeStep_{5.0}; // Maximum time step (days)
  double timeStepMultiplier_{1.01}; // Time step multiplier
  double totalSimulationTime_{100.0}; // Total simulation time (days)
  int reductionFactor_{6}; // Time step reduction factor
  std::vector<double> outputTimes_; // Specific output times
  std::optional<OutputMode> outputMode_;
  double outputInterval_{DefaultOutputInterval};
};

} // namespace Model

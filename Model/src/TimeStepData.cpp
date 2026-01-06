#include "TimeStepData.h"
#include <algorithm>
#include <QFile>
#include <QTextStream>
#include <QString>
namespace Model {

TimeStepData::TimeStepData() {
    // Initialize with default values (already done in header)
}

void TimeStepData::addOutputTime(double time) {
    // Add in sorted order and avoid duplicates
    auto it = std::lower_bound(outputTimes_.begin(), outputTimes_.end(), time);
    if (it == outputTimes_.end() || *it != time) {
        outputTimes_.insert(it, time);
    }
}

void TimeStepData::removeOutputTime(size_t index) {
    if (index < outputTimes_.size()) {
        outputTimes_.erase(outputTimes_.begin() + index);
    }
}

void TimeStepData::clearOutputTimes() {
    outputTimes_.clear();
}

bool TimeStepData::isValid() const {
    // Initial time step must be positive
    if (initialTimeStep_ <= 0.0) {
        return false;
    }

    // Maximum time step must be greater than or equal to initial
    if (maximumTimeStep_ < initialTimeStep_) {
        return false;
    }

    // Time step multiplier must be >= 1.0
    if (timeStepMultiplier_ < 1.0) {
        return false;
    }

    // Total simulation time must be positive
    if (totalSimulationTime_ <= 0.0) {
        return false;
    }

    // Reduction factor must be positive
    if (reductionFactor_ <= 0) {
        return false;
    }

    // All output times must be within simulation time range
    for (double time : outputTimes_) {
        if (time < 0.0 || time > totalSimulationTime_) {
            return false;
        }
    }

    return true;
}

std::string TimeStepData::validationMessage() const {
    if (initialTimeStep_ <= 0.0) {
        return "Initial time step must be positive";
    }

    if (maximumTimeStep_ < initialTimeStep_) {
        return "Maximum time step must be >= initial time step";
    }

    if (timeStepMultiplier_ < 1.0) {
        return "Time step multiplier must be >= 1.0";
    }

    if (totalSimulationTime_ <= 0.0) {
        return "Total simulation time must be positive";
    }

    if (reductionFactor_ <= 0) {
        return "Reduction factor must be positive";
    }

    for (double time : outputTimes_) {
        if (time < 0.0 || time > totalSimulationTime_) {
            return "Output times must be within [0, total simulation time]";
        }
    }

    return "Valid";
}

TimeStepData::SerializedData TimeStepData::serialize() const {
    SerializedData data;
    data.initialTimeStep = initialTimeStep_;
    data.maximumTimeStep = maximumTimeStep_;
    data.timeStepMultiplier = timeStepMultiplier_;
    data.totalSimulationTime = totalSimulationTime_;
    data.reductionFactor = reductionFactor_;
    data.outputTimes = outputTimes_;
    return data;
}

void TimeStepData::deserialize(const SerializedData& data) {
    initialTimeStep_ = data.initialTimeStep;
    maximumTimeStep_ = data.maximumTimeStep;
    timeStepMultiplier_ = data.timeStepMultiplier;
    totalSimulationTime_ = data.totalSimulationTime;
    reductionFactor_ = data.reductionFactor;
    outputTimes_ = data.outputTimes;
}

bool TimeStepData::exportToFile(const std::string& filepath, bool isTransient, std::string& errorMessage) const {
  if (!isTransient) {
    // No time file needed for steady-state
    return true;
  }

  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create time.dat";
    return false;
  }

  QTextStream out(&file);
  out << initialTimeStep_ << "\n";
  out << maximumTimeStep_ << "\n";
  out << timeStepMultiplier_ << "\n";
  out << totalSimulationTime_ << "\n";
  out << reductionFactor_ << "\n";

  if (outputTimes_.empty()) {
    out << "0\n";
  } else if (outputTimes_.size() == 1) {
    out << outputTimes_[0] << "\n";
  } else {
    out << "-" << outputTimes_.size() << "\n";
    for (double t : outputTimes_) {
      out << t << "\n";
    }
  }

  return true;
}

} // namespace Model
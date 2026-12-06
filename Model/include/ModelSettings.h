#pragma once

#include "ModelExport.h"
#include <QVariant>

namespace Model {

/**
 * @brief Model simulation settings
 * Stores all simulation parameters and configuration options
 */
class MODEL_EXPORT ModelSettings {
public:
  ModelSettings();
  ModelSettings(const ModelSettings&) = default;
  ModelSettings& operator=(const ModelSettings&) = default;
  ModelSettings(ModelSettings&&) noexcept = default;
  ModelSettings& operator=(ModelSettings&&) noexcept = default;
  ~ModelSettings() = default;

  // Model type enum
  enum class ModelType {
    Forward = 0, // Forward modeling (prediction)
    Inverse = 1 // Inverse modeling (parameter estimation)
  };

  // Simulation type enum (4 types from old VSAFTGUI)
  enum class SimulationType {
    SteadyStateFlow = 0, // Steady State Flow
    TransientFlow = 1, // Transient Flow
    SteadyFlowTransientTransport = 2, // Steady State Flow & Transient Transport
    TransientFlowTransientTransport = 3 // Transient Flow & Transient Transport
  };

  struct InverseControl {
    int maxIterations{200};
    double varianceTolerance{1e-8};
    double headTolerance{1e-8};
    double conductivityStabilizer{10.0};
    double headStabilizer{10.0};
    double dynamicStabilizer{100.0};
    bool invertConductivity{true};
    bool invertStorage{false};

    bool operator==(const InverseControl&) const = default;

    bool isValid() const {
      const auto validTolerance = [](double value) { return value >= 1e-10 && value <= 1.0; };
      const auto validStabilizer = [](double value) { return value >= 0.01 && value <= 1000.0; };
      return maxIterations >= 1 && maxIterations <= 10000 &&
             validTolerance(varianceTolerance) && validTolerance(headTolerance) &&
             validStabilizer(conductivityStabilizer) && validStabilizer(headStabilizer) &&
             validStabilizer(dynamicStabilizer);
    }
  };

  const InverseControl& inverseControl() const { return inverseControl_; }
  void setInverseControl(const InverseControl& control) { inverseControl_ = control; }

  bool exportProblemFile(const std::string& filepath, std::string& errorMessage) const;
  bool exportInverseFiles(const std::string& directory, std::string& errorMessage) const;
  bool exportSimulationFile(const std::string& filepath, std::string& errorMessage) const;
  // Problem Definition
  QString title() const { return title_; }
  SimulationType simulationType() const { return simulationType_; }
  ModelType modelType() const { return modelType_; }

  void setTitle(const QString& title) { title_ = title; }
  void setSimulationType(const SimulationType type) { simulationType_ = type; }
  void setModelType(const ModelType type) { modelType_ = type; }


  // Helper methods to check simulation capabilities
  /**
   * @brief Check if simulation includes solute transport
   * @return true if simulation type includes transport (types 2-3)
   */
  bool hasTransport() const {
    return simulationType_ == SimulationType::SteadyFlowTransientTransport ||
           simulationType_ == SimulationType::TransientFlowTransientTransport;
  }

  /**
   * @brief Check if simulation is transient (time-dependent)
   * @return true if simulation type is transient (types 1, 3)
   */
  bool isTransient() const {
    return simulationType_ == SimulationType::TransientFlow ||
           simulationType_ == SimulationType::TransientFlowTransientTransport;
  }

  /**
   * @brief Check if model is inverse (parameter estimation)
   * @return true if model type is Inverse
   */
  bool isInverse() const {
    return modelType_ == ModelType::Inverse;
  }

  // Simulation Control
  bool isPicard() const { return isPicard_; }
  int storageScheme() const { return storageScheme_; }
  bool isConstantConductivity() const { return isConstantConductivity_; }
  int maxIterations() const { return maxIterations_; }
  double headTolerance() const { return headTolerance_; }

  void setIsPicard(const bool picard) { isPicard_ = picard; }
  void setStorageScheme(const int scheme) { storageScheme_ = scheme; }
  void setIsConstantConductivity(const bool constant) { isConstantConductivity_ = constant; }
  void setMaxIterations(const int value) { maxIterations_ = value; }
  void setHeadTolerance(const double value) { headTolerance_ = value; }

  // Time stepping lives in TimeStepData (ProjectManager::timeStepData), not here.

  // Transport Properties
  bool isPressureHead() const { return isPressureHead_; }
  bool tracePulse() const { return tracePulse_; }
  double partitioning() const { return partitioning_; }
  double forwardRate() const { return forwardRate_; }
  double backwardRate() const { return backwardRate_; }
  double equilibrium() const { return equilibrium_; }
  double decay() const { return decay_; }

  void setIsPressureHead(const bool pressure) { isPressureHead_ = pressure; }
  void setTracePulse(const bool trace) { tracePulse_ = trace; }
  void setPartitioning(const double value) { partitioning_ = value; }
  void setForwardRate(const double value) { forwardRate_ = value; }
  void setBackwardRate(const double value) { backwardRate_ = value; }
  void setEquilibrium(const double value) { equilibrium_ = value; }
  void setDecay(const double value) { decay_ = value; }

  // Output Control
  QString outputDirectory() const { return outputDirectory_; }
  bool saveVTK() const { return saveVTK_; }
  bool saveTecplot() const { return saveTecplot_; }
  int outputInterval() const { return outputInterval_; }

  void setOutputDirectory(const QString& dir) { outputDirectory_ = dir; }
  void setSaveVTK(const bool enable) { saveVTK_ = enable; }
  void setSaveTecplot(const bool enable) { saveTecplot_ = enable; }
  void setOutputInterval(const int value) { outputInterval_ = value; }

  // Legacy getters (for backward compatibility)
  double convergenceCriteria() const { return headTolerance_; }
  static double relaxationFactor() { return 1.0; }

  void setConvergenceCriteria(const double value) { headTolerance_ = value; }

  static void setRelaxationFactor(double /*value*/) {
    /* deprecated */
  }

  // Generic setting access (for compatibility)
  QVariant getSetting(const QString& key) const;
  QMap<QString, QVariant> getAllSettings() const;
  void setSetting(const QString& key, const QVariant& value);

  // Validation
  bool isValid() const;
  QString validationError() const;

  // Reset to defaults
  void resetToDefaults();

private:
  // Problem Definition
  QString title_{"VSAFT3 Project"};
  SimulationType simulationType_{SimulationType::SteadyStateFlow};
  ModelType modelType_{ModelType::Forward};

  // Simulation Control
  bool isPicard_{true};
  int storageScheme_{0}; // 0=Consistent, 1=Lumped, 2=Diagonal Lumping
  bool isConstantConductivity_{true};
  int maxIterations_{1000};
  double headTolerance_{1e-6};

  InverseControl inverseControl_;

  // Transport Properties
  bool isPressureHead_{true};
  bool tracePulse_{false};
  double partitioning_{0.0};
  double forwardRate_{0.0};
  double backwardRate_{0.0};
  double equilibrium_{0.0};
  double decay_{0.0};

  // Output Control
  QString outputDirectory_;
  bool saveVTK_{true};
  bool saveTecplot_{false};
  int outputInterval_{10};

  void initializeDefaults();
};

} // namespace Model

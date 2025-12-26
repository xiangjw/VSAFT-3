#pragma once

#include "ModelExport.h"
#include <QString>
#include <QMap>
#include <QVariant>

namespace Model {

/**
 * @brief Model simulation settings
 * Stores all simulation parameters and configuration options
 */
class MODEL_EXPORT ModelSettings {
public:
    ModelSettings();
    ~ModelSettings() = default;

    // Simulation type
    enum class SimulationType {
        SteadyState,
        Transient
    };

    // Getters
    SimulationType simulationType() const { return simulationType_; }
    double convergenceCriteria() const { return convergenceCriteria_; }
    int maxIterations() const { return maxIterations_; }
    double relaxationFactor() const { return relaxationFactor_; }
    double timeStep() const { return timeStep_; }
    double totalTime() const { return totalTime_; }
    int outputInterval() const { return outputInterval_; }
    QString outputDirectory() const { return outputDirectory_; }
    bool saveVTK() const { return saveVTK_; }
    bool saveTecplot() const { return saveTecplot_; }
    
    // Generic setting access (for compatibility)
    QVariant getSetting(const QString& key) const;
    QMap<QString, QVariant> getAllSettings() const;

    // Setters
    void setSimulationType(SimulationType type) { simulationType_ = type; }
    void setConvergenceCriteria(double value) { convergenceCriteria_ = value; }
    void setMaxIterations(int value) { maxIterations_ = value; }
    void setRelaxationFactor(double value) { relaxationFactor_ = value; }
    void setTimeStep(double value) { timeStep_ = value; }
    void setTotalTime(double value) { totalTime_ = value; }
    void setOutputInterval(int value) { outputInterval_ = value; }
    void setOutputDirectory(const QString& dir) { outputDirectory_ = dir; }
    void setSaveVTK(bool enable) { saveVTK_ = enable; }
    void setSaveTecplot(bool enable) { saveTecplot_ = enable; }
    
    // Generic setting setter
    void setSetting(const QString& key, const QVariant& value);

    // Validation
    bool isValid() const;
    QString validationError() const;

    // Reset to defaults
    void resetToDefaults();

private:
    SimulationType simulationType_{SimulationType::SteadyState};
    double convergenceCriteria_{1e-6};
    int maxIterations_{1000};
    double relaxationFactor_{1.0};
    double timeStep_{1.0};           // days
    double totalTime_{100.0};        // days
    int outputInterval_{10};         // timesteps
    QString outputDirectory_;
    bool saveVTK_{true};
    bool saveTecplot_{false};

    void initializeDefaults();
};

} // namespace Model
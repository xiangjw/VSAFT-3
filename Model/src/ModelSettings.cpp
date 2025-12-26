#include "ModelSettings.h"
#include <QStandardPaths>
#include <QDir>

namespace Model {

ModelSettings::ModelSettings() {
    initializeDefaults();
}

void ModelSettings::initializeDefaults() {
    simulationType_ = SimulationType::SteadyState;
    convergenceCriteria_ = 1e-6;
    maxIterations_ = 1000;
    relaxationFactor_ = 1.0;
    timeStep_ = 1.0;
    totalTime_ = 100.0;
    outputInterval_ = 10;
    outputDirectory_ = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/VSAFT3/Output";
    saveVTK_ = true;
    saveTecplot_ = false;
}

QVariant ModelSettings::getSetting(const QString& key) const {
    if (key == "simulationType") return static_cast<int>(simulationType_);
    if (key == "convergenceCriteria") return convergenceCriteria_;
    if (key == "maxIterations") return maxIterations_;
    if (key == "relaxationFactor") return relaxationFactor_;
    if (key == "timeStep") return timeStep_;
    if (key == "totalTime") return totalTime_;
    if (key == "outputInterval") return outputInterval_;
    if (key == "outputDirectory") return outputDirectory_;
    if (key == "saveVTK") return saveVTK_;
    if (key == "saveTecplot") return saveTecplot_;
    return QVariant();
}

QMap<QString, QVariant> ModelSettings::getAllSettings() const {
    QMap<QString, QVariant> settings;
    settings["simulationType"] = static_cast<int>(simulationType_);
    settings["convergenceCriteria"] = convergenceCriteria_;
    settings["maxIterations"] = maxIterations_;
    settings["relaxationFactor"] = relaxationFactor_;
    settings["timeStep"] = timeStep_;
    settings["totalTime"] = totalTime_;
    settings["outputInterval"] = outputInterval_;
    settings["outputDirectory"] = outputDirectory_;
    settings["saveVTK"] = saveVTK_;
    settings["saveTecplot"] = saveTecplot_;
    return settings;
}

void ModelSettings::setSetting(const QString& key, const QVariant& value) {
    if (key == "simulationType") simulationType_ = static_cast<SimulationType>(value.toInt());
    else if (key == "convergenceCriteria") convergenceCriteria_ = value.toDouble();
    else if (key == "maxIterations") maxIterations_ = value.toInt();
    else if (key == "relaxationFactor") relaxationFactor_ = value.toDouble();
    else if (key == "timeStep") timeStep_ = value.toDouble();
    else if (key == "totalTime") totalTime_ = value.toDouble();
    else if (key == "outputInterval") outputInterval_ = value.toInt();
    else if (key == "outputDirectory") outputDirectory_ = value.toString();
    else if (key == "saveVTK") saveVTK_ = value.toBool();
    else if (key == "saveTecplot") saveTecplot_ = value.toBool();
}

bool ModelSettings::isValid() const {
    if (convergenceCriteria_ <= 0) return false;
    if (maxIterations_ <= 0) return false;
    if (relaxationFactor_ <= 0 || relaxationFactor_ > 2.0) return false;
    if (simulationType_ == SimulationType::Transient) {
        if (timeStep_ <= 0) return false;
        if (totalTime_ <= 0) return false;
        if (outputInterval_ <= 0) return false;
    }
    return true;
}

QString ModelSettings::validationError() const {
    if (convergenceCriteria_ <= 0) return "Convergence criteria must be positive";
    if (maxIterations_ <= 0) return "Max iterations must be positive";
    if (relaxationFactor_ <= 0 || relaxationFactor_ > 2.0) return "Relaxation factor must be between 0 and 2";
    if (simulationType_ == SimulationType::Transient) {
        if (timeStep_ <= 0) return "Time step must be positive";
        if (totalTime_ <= 0) return "Total time must be positive";
        if (outputInterval_ <= 0) return "Output interval must be positive";
    }
    return QString();
}

void ModelSettings::resetToDefaults() {
    initializeDefaults();
}

} // namespace Model
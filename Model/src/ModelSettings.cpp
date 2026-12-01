#include "ModelSettings.h"
#include <algorithm>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include "SimulationFileWrite.h"
#include <QString>

namespace Model {

ModelSettings::ModelSettings() {
  initializeDefaults();
}

void ModelSettings::initializeDefaults() {
  title_ = "VSAFT3 Project";
  simulationType_ = SimulationType::SteadyStateFlow;
  modelType_ = ModelType::Forward;

  isPicard_ = true;
  storageScheme_ = 0;
  isConstantConductivity_ = true;
  maxIterations_ = 1000;
  headTolerance_ = 1e-6;

  timeStepInitial_ = 1.0;
  timeStepMaximum_ = 100.0;
  timeStepMultiplier_ = 1.2;
  totalTime_ = 1000.0;
  maxTimeStepReductions_ = 5;

  isPressureHead_ = true;
  tracePulse_ = false;
  partitioning_ = 0.0;
  forwardRate_ = 0.0;
  backwardRate_ = 0.0;
  equilibrium_ = 0.0;
  decay_ = 0.0;

  outputDirectory_ = "";
  saveVTK_ = true;
  saveTecplot_ = false;
  outputInterval_ = 10;
}

void ModelSettings::resetToDefaults() {
  initializeDefaults();
}

bool ModelSettings::isValid() const {
  if (title_.trimmed().isEmpty()) {
    return false;
  }

  if (maxIterations_ < 1) {
    return false;
  }

  if (headTolerance_ <= 0.0) {
    return false;
  }

  // Validate time stepping for transient simulations
  if (simulationType_ == SimulationType::TransientFlow ||
      simulationType_ == SimulationType::TransientFlowTransientTransport) {

    if (timeStepInitial_ <= 0.0 || timeStepMaximum_ <= 0.0) {
      return false;
    }

    if (timeStepMultiplier_ < 1.0) {
      return false;
    }

    if (totalTime_ <= 0.0) {
      return false;
    }
  }

  if (outputInterval_ < 1) {
    return false;
  }

  return true;
}

QString ModelSettings::validationError() const {
  if (title_.trimmed().isEmpty()) {
    return "Project title cannot be empty";
  }

  if (maxIterations_ < 1) {
    return "Maximum iterations must be at least 1";
  }

  if (headTolerance_ <= 0.0) {
    return "Head tolerance must be greater than 0";
  }

  // Validate time stepping for transient simulations
  if (simulationType_ == SimulationType::TransientFlow ||
      simulationType_ == SimulationType::TransientFlowTransientTransport) {

    if (timeStepInitial_ <= 0.0) {
      return "Initial time step must be greater than 0";
    }

    if (timeStepMaximum_ <= 0.0) {
      return "Maximum time step must be greater than 0";
    }

    if (timeStepMultiplier_ < 1.0) {
      return "Time step multiplier must be at least 1.0";
    }

    if (totalTime_ <= 0.0) {
      return "Total simulation time must be greater than 0";
    }
  }

  if (outputInterval_ < 1) {
    return "Output interval must be at least 1";
  }

  return {};
}

QVariant ModelSettings::getSetting(const QString& key) const {
  if (key == "Title")
    return title_;
  if (key == "Simulation Type")
    return static_cast<int>(simulationType_);
  if (key == "Model Type")
    return static_cast<int>(modelType_); // ✅ FIXED: Use modelType_ enum
  if (key == "Iteration Scheme")
    return isPicard_;
  if (key == "Storage Scheme")
    return storageScheme_;
  if (key == "Conductivity Variation")
    return isConstantConductivity_;
  if (key == "Maximum Iterations")
    return maxIterations_;
  if (key == "Head Tolerance")
    return headTolerance_;
  if (key == "Time Step Initial")
    return timeStepInitial_;
  if (key == "Time Step Maximum")
    return timeStepMaximum_;
  if (key == "Time Step Multiplier")
    return timeStepMultiplier_;
  if (key == "Total Time")
    return totalTime_;
  if (key == "Max Time Step Reductions")
    return maxTimeStepReductions_;
  if (key == "Pressure Head")
    return isPressureHead_;
  if (key == "Trace Pulse")
    return tracePulse_;
  if (key == "Partitioning")
    return partitioning_;
  if (key == "Forward Rate")
    return forwardRate_;
  if (key == "Backward Rate")
    return backwardRate_;
  if (key == "Equilibrium")
    return equilibrium_;
  if (key == "Decay")
    return decay_;
  if (key == "Output Directory")
    return outputDirectory_;
  if (key == "Save VTK")
    return saveVTK_;
  if (key == "Save Tecplot")
    return saveTecplot_;
  if (key == "Output Interval")
    return outputInterval_;

  return {};
}

void ModelSettings::setSetting(const QString& key, const QVariant& value) {
  if (key == "Title")
    title_ = value.toString();
  else if (key == "Simulation Type")
    simulationType_ = static_cast<SimulationType>(value.toInt());
  else if (key == "Model Type")
    modelType_ = static_cast<ModelType>(value.toInt()); // ✅ FIXED: Use modelType_ enum
  else if (key == "Iteration Scheme")
    isPicard_ = value.toBool();
  else if (key == "Storage Scheme")
    storageScheme_ = value.toInt();
  else if (key == "Conductivity Variation")
    isConstantConductivity_ = value.toBool();
  else if (key == "Maximum Iterations")
    maxIterations_ = value.toInt();
  else if (key == "Head Tolerance")
    headTolerance_ = value.toDouble();
  else if (key == "Time Step Initial")
    timeStepInitial_ = value.toDouble();
  else if (key == "Time Step Maximum")
    timeStepMaximum_ = value.toDouble();
  else if (key == "Time Step Multiplier")
    timeStepMultiplier_ = value.toDouble();
  else if (key == "Total Time")
    totalTime_ = value.toDouble();
  else if (key == "Max Time Step Reductions")
    maxTimeStepReductions_ = value.toInt();
  else if (key == "Pressure Head")
    isPressureHead_ = value.toBool();
  else if (key == "Trace Pulse")
    tracePulse_ = value.toBool();
  else if (key == "Partitioning")
    partitioning_ = value.toDouble();
  else if (key == "Forward Rate")
    forwardRate_ = value.toDouble();
  else if (key == "Backward Rate")
    backwardRate_ = value.toDouble();
  else if (key == "Equilibrium")
    equilibrium_ = value.toDouble();
  else if (key == "Decay")
    decay_ = value.toDouble();
  else if (key == "Output Directory")
    outputDirectory_ = value.toString();
  else if (key == "Save VTK")
    saveVTK_ = value.toBool();
  else if (key == "Save Tecplot")
    saveTecplot_ = value.toBool();
  else if (key == "Output Interval")
    outputInterval_ = value.toInt();
}

QMap<QString, QVariant> ModelSettings::getAllSettings() const {
  QMap<QString, QVariant> settings;

  settings["Title"] = title_;
  settings["Simulation Type"] = static_cast<int>(simulationType_);
  settings["Model Type"] = static_cast<int>(modelType_); // ✅ FIXED: Use modelType_ enum
  settings["Iteration Scheme"] = isPicard_;
  settings["Storage Scheme"] = storageScheme_;
  settings["Conductivity Variation"] = isConstantConductivity_;
  settings["Maximum Iterations"] = maxIterations_;
  settings["Head Tolerance"] = headTolerance_;
  settings["Time Step Initial"] = timeStepInitial_;
  settings["Time Step Maximum"] = timeStepMaximum_;
  settings["Time Step Multiplier"] = timeStepMultiplier_;
  settings["Total Time"] = totalTime_;
  settings["Max Time Step Reductions"] = maxTimeStepReductions_;
  settings["Pressure Head"] = isPressureHead_;
  settings["Trace Pulse"] = tracePulse_;
  settings["Partitioning"] = partitioning_;
  settings["Forward Rate"] = forwardRate_;
  settings["Backward Rate"] = backwardRate_;
  settings["Equilibrium"] = equilibrium_;
  settings["Decay"] = decay_;
  settings["Output Directory"] = outputDirectory_;
  settings["Save VTK"] = saveVTK_;
  settings["Save Tecplot"] = saveTecplot_;
  settings["Output Interval"] = outputInterval_;

  return settings;
}

QString modelTypeToString(const ModelSettings::ModelType type) {
  switch (type) {
    case ModelSettings::ModelType::Forward:
      return "Forward";
    case ModelSettings::ModelType::Inverse:
      return "Inverse";
    default:
      return "Unknown";
  }
}

ModelSettings::ModelType stringToModelType(const QString& str) {
  if (str == "Forward")
    return ModelSettings::ModelType::Forward;
  if (str == "Inverse")
    return ModelSettings::ModelType::Inverse;
  return ModelSettings::ModelType::Forward; // Default
}

QString simulationTypeToString(const ModelSettings::SimulationType type) {
  switch (type) {
    case ModelSettings::SimulationType::SteadyStateFlow:
      return "Steady State Flow";
    case ModelSettings::SimulationType::TransientFlow:
      return "Transient Flow";
    case ModelSettings::SimulationType::SteadyFlowTransientTransport:
      return "Steady Flow & Transient Transport";
    case ModelSettings::SimulationType::TransientFlowTransientTransport:
      return "Transient Flow & Transient Transport";
    default:
      return "Unknown";
  }
}

bool ModelSettings::exportProblemFile(const std::string& filepath, std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create problem.dat";
    return false;
  }

  QTextStream out(&file);
  // SLE3D reads: title, mponly (1 = forward), nout, kprob (1-4), kfltyp (2 = 3-D), ihead (1 = total head).
  out << '"' << QString(title_).replace('"', ' ') << "\"\n";
  out << (modelType_ == ModelType::Forward ? 1 : 0) << "\n";
  out << 0 << "\n";
  out << static_cast<int>(simulationType_) + 1 << "\n";
  out << 2 << "\n";
  out << (isPressureHead_ ? 0 : 1) << "\n";

  return finishSimulationFile(out, file, errorMessage);
}

// sle.con, prior.con and hard.dat, which the solver reads only for an inverse run. No GUI setting
// exists for them yet, so these are the defaults from the reference 3-D inverse case (Kx and Ky estimated).
bool ModelSettings::exportInverseFiles(const std::string& directory, std::string& errorMessage) const {
  const auto write = [&](const char* name, const QString& text) {
    QFile file(QString::fromStdString(directory + "/" + name));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
      errorMessage = std::string("Cannot create ") + name;
      return false;
    }
    QTextStream out(&file);
    out << text;
    return finishSimulationFile(out, file, errorMessage);
  };
  QString prior = "1\n0\n1 1 0 0\n0 0 0 0\n0 0 0 0\n700 700 50 1 6\n700 700 50 1 6\n1 1 0 0 6\n1 1 50 0 6\n";
  for (int i = 0; i < 12; ++i) prior += "1 1 0 0 6\n";
  return write("sle.con", "0\n0\n0\n0\n2\n1\n0\n200\n1E-08\n1E-08\n1\n1\n10\n10\n100\n") &&
         write("prior.con", prior) && write("hard.dat", "0\n");
}

bool ModelSettings::exportSimulationFile(const std::string& filepath, std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create simulation.dat";
    return false;
  }

  // itschm (1 Picard, 2 Newton), lump (0-2), nvar (0/1), itermx (>=2), xif, xic, tol, epsf, epsv, epsc.
  QTextStream out(&file);
  out << (isPicard_ ? 1 : 2) << "\n"
      << storageScheme_ << "\n"
      << (isConstantConductivity_ ? 0 : 1) << "\n"
      << std::max(maxIterations_, 2) << "\n"
      << "1.0\n1.0\n"
      << QString::number(headTolerance_, 'g', 10) << "\n"
      << "1.0e-10\n1.0e-10\n1.0e-10\n";

  return finishSimulationFile(out, file, errorMessage);
}

} // namespace Model

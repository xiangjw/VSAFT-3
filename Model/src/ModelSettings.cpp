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

  inverseControl_ = {};

  isPressureHead_ = true;
  tracePulse_ = false;
  partitioning_ = 0.0;
  forwardRate_ = 0.0;
  backwardRate_ = 0.0;
  equilibrium_ = 0.0;
  decay_ = 0.0;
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

  return {};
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

bool ModelSettings::exportInverseFiles(const std::string& directory, std::string& errorMessage) const {
  const auto& control = inverseControl();
  if (!control.isValid()) {
    errorMessage = "Invalid inverse iteration settings";
    return false;
  }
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
  QString sle;
  {
    QTextStream out(&sle);
    out.setRealNumberPrecision(15);
    // Keep the reference diagnostics, SVD choice and iteration mode.
    out << "0\n0\n0\n0\n2\n1\n0\n" << control.maxIterations << '\n'
        << control.varianceTolerance << '\n' << control.headTolerance << '\n'
        << "1\n1\n" // Simultaneous SLE and the reference MaxLoop field.
        << control.conductivityStabilizer << '\n' << control.headStabilizer << '\n'
        << control.dynamicStabilizer << '\n';
  }
  const int invertK = control.invertConductivity;
  const int invertSs = isTransient() && control.invertStorage;
  QString prior = QStringLiteral("1\n0\n%1 %1 0 %2\n0 0 0 0\n0 0 0 0\n")
                      .arg(invertK).arg(invertSs);
  prior += "700 700 50 1 6\n700 700 50 1 6\n1 1 0 0 6\n";
  // An estimated parameter needs a positive variance. Use unit log variance for Ss,
  // as for K, and retain the reference Ss scales and covariance model.
  prior += QStringLiteral("1 1 50 %1 6\n").arg(invertSs);
  for (int i = 0; i < 12; ++i) prior += "1 1 0 0 6\n";
  return write("sle.con", sle) && write("prior.con", prior) && write("hard.dat", "0\n");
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

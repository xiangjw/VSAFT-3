#include "BoundaryConditionData.h"
#include <algorithm>
#include <iomanip>
#include <QFile>
#include <QTextStream>
#include <QString>

namespace Model {

// ========== BCType Conversion ==========

std::string bcTypeToString(const BCType type) {
  switch (type) {
    case BCType::Head:
      return "Head";
    case BCType::Flux:
      return "Flux";
    case BCType::Concentration:
      return "Conc.";
    case BCType::ConcFlux:
      return "Conc. Flux";
    case BCType::HeadConc:
      return "Head/Conc.";
    case BCType::FluxConc:
      return "Flux/Conc.";
    default:
      return "Unknown";
  }
}

BCType stringToBCType(const std::string& str) {
  if (str == "Head")
    return BCType::Head;
  if (str == "Flux")
    return BCType::Flux;
  if (str == "Conc.")
    return BCType::Concentration;
  if (str == "Conc. Flux")
    return BCType::ConcFlux;
  if (str == "Head/Conc.")
    return BCType::HeadConc;
  if (str == "Flux/Conc.")
    return BCType::FluxConc;
  return BCType::Head; // Default
}

// ========== BCDefinition Implementation ==========

BCDefinition::BCDefinition() {
  values[0.0] = 0.0; // Default: constant value of 0 at time 0
}

BCDefinition::BCDefinition(const double constantValue) {
  values[0.0] = constantValue;
}

double BCDefinition::getValueAtTime(const double time) const {
  if (values.empty())
    return 0.0;

  auto it = values.lower_bound(time);

  // Exact match
  if (it != values.end() && it->first == time) {
    return it->second;
  }

  // Before first time point
  if (it == values.begin()) {
    return it->second;
  }

  // After last time point
  if (it == values.end()) {
    return values.rbegin()->second;
  }

  // Linear interpolation between two points
  auto it2 = it;
  --it;
  double t1 = it->first;
  double v1 = it->second;
  double t2 = it2->first;
  double v2 = it2->second;

  return v1 + (v2 - v1) * (time - t1) / (t2 - t1);
}

void BCDefinition::setConstantValue(const double value) {
  values.clear();
  values[0.0] = value;
}

void BCDefinition::addTimeValue(const double time, const double value) {
  values[time] = value;
}

void BCDefinition::clear() {
  values.clear();
}

// ========== BoundaryCondition Implementation ==========

BoundaryCondition::BoundaryCondition()
  : flowBC_(100.0) {
  // Default head value
}

BoundaryCondition::BoundaryCondition(const std::string& name, const BCType type)
  : name_(name), type_(type), flowBC_(100.0) {}

void BoundaryCondition::setColor(const unsigned char r, const unsigned char g, const unsigned char b) {
  color_[0] = r;
  color_[1] = g;
  color_[2] = b;
}

void BoundaryCondition::getColor(unsigned char& r, unsigned char& g, unsigned char& b) const {
  r = color_[0];
  g = color_[1];
  b = color_[2];
}

bool BoundaryCondition::isValid() const {
  if (name_.empty())
    return false;

  // Check that appropriate BC definitions are active based on type
  switch (type_) {
    case BCType::Head:
    case BCType::Flux:
      return flowBC_.active && !flowBC_.values.empty();

    case BCType::Concentration:
    case BCType::ConcFlux:
      return transportBC_.active && !transportBC_.values.empty();

    case BCType::HeadConc:
    case BCType::FluxConc:
      return (flowBC_.active && !flowBC_.values.empty()) ||
             (transportBC_.active && !transportBC_.values.empty());

    default:
      return false;
  }
}

std::string BoundaryCondition::getValidationMessage() const {
  if (name_.empty()) {
    return "BC name cannot be empty";
  }

  if (!isValid()) {
    return "BC must have at least one active component with values";
  }

  return "Valid";
}

void BoundaryCondition::serialize(std::ostream& out) const {
  out << id_ << " " << name_ << " " << static_cast<int>(type_) << " ";
  out << static_cast<int>(color_[0]) << " "
      << static_cast<int>(color_[1]) << " "
      << static_cast<int>(color_[2]) << "\n";

  // Serialize flow BC
  out << flowBC_.active << " " << flowBC_.values.size() << "\n";
  for (const auto& [time, value] : flowBC_.values) {
    out << std::setprecision(10) << time << " " << value << "\n";
  }

  // Serialize transport BC
  out << transportBC_.active << " " << transportBC_.values.size() << "\n";
  for (const auto& [time, value] : transportBC_.values) {
    out << std::setprecision(10) << time << " " << value << "\n";
  }
}

bool BoundaryCondition::deserialize(std::istream& in) {
  int typeInt, r, g, b;
  in >> id_ >> name_ >> typeInt >> r >> g >> b;
  if (!in)
    return false;

  type_ = static_cast<BCType>(typeInt);
  color_[0] = static_cast<unsigned char>(r);
  color_[1] = static_cast<unsigned char>(g);
  color_[2] = static_cast<unsigned char>(b);

  // Deserialize flow BC
  size_t flowSize;
  in >> flowBC_.active >> flowSize;
  flowBC_.values.clear();
  for (size_t i = 0; i < flowSize; ++i) {
    double time, value;
    in >> time >> value;
    if (!in)
      return false;
    flowBC_.values[time] = value;
  }

  // Deserialize transport BC
  size_t transportSize;
  in >> transportBC_.active >> transportSize;
  transportBC_.values.clear();
  for (size_t i = 0; i < transportSize; ++i) {
    double time, value;
    in >> time >> value;
    if (!in)
      return false;
    transportBC_.values[time] = value;
  }

  return true;
}

// ========== BoundaryConditionData Implementation ==========

BoundaryConditionData::BoundaryConditionData() = default;

int BoundaryConditionData::addBC(const BoundaryCondition& bc) {
  BoundaryCondition newBC = bc;
  newBC.setId(nextBCId_++);
  boundaryConditions_.push_back(newBC);
  emit bcsChanged();
  return newBC.getId();
}

bool BoundaryConditionData::removeBC(int bcId) {
  auto it = std::find_if(boundaryConditions_.begin(), boundaryConditions_.end(),
                         [bcId](const BoundaryCondition& bc) { return bc.getId() == bcId; });

  if (it == boundaryConditions_.end()) {
    return false;
  }

  boundaryConditions_.erase(it);
  emit bcsChanged();
  return true;
}

bool BoundaryConditionData::updateBC(int bcId, const BoundaryCondition& updated) {
  if (bcId <= 0)
    return false;

  auto it = std::find_if(boundaryConditions_.begin(), boundaryConditions_.end(),
                         [bcId](const BoundaryCondition& bc) { return bc.getId() == bcId; });

  if (it == boundaryConditions_.end())
    return false;

  // Preserve the ID when updating
  BoundaryCondition updatedBC = updated;
  updatedBC.setId(bcId);

  *it = updatedBC;

  emit bcsChanged(); // ✅ Signal emission

  return true;
}

BoundaryCondition* BoundaryConditionData::getBC(int id) {
  auto it = std::find_if(boundaryConditions_.begin(), boundaryConditions_.end(),
                         [id](const BoundaryCondition& bc) { return bc.getId() == id; });

  return it != boundaryConditions_.end() ? &*it : nullptr;
}

const BoundaryCondition* BoundaryConditionData::getBC(int id) const {
  auto it = std::find_if(boundaryConditions_.begin(), boundaryConditions_.end(),
                         [id](const BoundaryCondition& bc) { return bc.getId() == id; });

  return it != boundaryConditions_.end() ? &*it : nullptr;
}

void BoundaryConditionData::clearBCs() {
  boundaryConditions_.clear();
  nextBCId_ = 1;
  emit bcsChanged();
}

void BoundaryConditionData::directAddBC(const BoundaryCondition& bc) {
  boundaryConditions_.push_back(bc);
  nextBCId_ = std::max(nextBCId_, bc.getId() + 1);
}

std::string BoundaryConditionData::generateNextBCName() const {
  int maxNumber = 0;

  // Find highest BC number
  for (const auto& bc : boundaryConditions_) {
    const std::string& name = bc.getName();
    if (name.substr(0, 2) == "BC" && name.length() > 2) {
      try {
        int num = std::stoi(name.substr(2));
        maxNumber = std::max(maxNumber, num);
      } catch (...) {
        // Ignore non-numeric suffixes
      }
    }
  }

  return "BC" + std::to_string(maxNumber + 1);
}

int BoundaryConditionData::countNodesWithBC(const int bcId, const std::map<long, int>& nodeAssignments) {
  int count = 0;
  for (const auto& [nodeId, assignedBcId] : nodeAssignments) {
    if (assignedBcId == bcId) {
      count++;
    }
  }
  return count;
}


bool BoundaryConditionData::isValid() const {
  // All BCs must be valid
  for (const auto& bc : boundaryConditions_) {
    if (!bc.isValid()) {
      return false;
    }
  }

  return true;
}

std::string BoundaryConditionData::getValidationMessage() const {
  for (const auto& bc : boundaryConditions_) {
    if (!bc.isValid()) {
      return "BC '" + bc.getName() + "': " + bc.getValidationMessage();
    }
  }

  return "Valid";
}

void BoundaryConditionData::serialize(std::ostream& out) const {
  // Write BC count
  out << boundaryConditions_.size() << "\n";

  // Write each BC
  for (const auto& bc : boundaryConditions_) {
    bc.serialize(out);
  }

  out << nextBCId_ << "\n";
}

bool BoundaryConditionData::deserialize(std::istream& in) {
  clearBCs();

  // Read BC count
  size_t bcCount;
  in >> bcCount;
  if (!in)
    return false;

  // Read each BC
  for (size_t i = 0; i < bcCount; ++i) {
    BoundaryCondition bc;
    if (!bc.deserialize(in)) {
      return false;
    }
    boundaryConditions_.push_back(bc);
  }

  in >> nextBCId_;
  if (!in)
    return false;

  return true;
}


bool BoundaryConditionData::exportToFile(const std::string& filepath, const bool hasTransport,
                                         std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create bc.dat";
    return false;
  }

  QTextStream out(&file);
  out << QString("%1\n").arg(boundaryConditions_.size(), 8);

  for (const auto& bc : boundaryConditions_) {
    const auto& flowBC = bc.getFlowBC();

    // Flow BC
    if (flowBC.active && !flowBC.values.empty()) {
      bool isFlux = bc.getType() == BCType::Flux;
      out << QString::number(isFlux ? 1 : 2).rightJustified(15) << "\n";
      out << QString::number(flowBC.values.size()).rightJustified(15) << "\n";

      for (const auto& [time, value] : flowBC.values) {
        out << QString::number(time, 'G', 5).rightJustified(15) << QString::number(value, 'G', 5).rightJustified(15)
            << "\n";
      }
    } else {
      out << QString::number(0).rightJustified(15) << "\n";
    }

    // Transport BC
    if (hasTransport) {
      const auto& transBC = bc.getTransportBC();
      if (transBC.active && !transBC.values.empty()) {
        bool isFlux = bc.getType() == BCType::ConcFlux;
        out << QString::number(isFlux ? 1 : 2).rightJustified(15) << "\n";
        out << QString::number(transBC.values.size()).rightJustified(15) << "\n";

        for (const auto& [time, value] : transBC.values) {
          out << QString::number(time, 'G', 5).rightJustified(15) << QString::number(value, 'G', 5).rightJustified(15)
              << "\n";
        }
      } else {
        out << QString::number(0).rightJustified(15) << "\n";
      }
    }
  }

  return true;
}

} // namespace Model
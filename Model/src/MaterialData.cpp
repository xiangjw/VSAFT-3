#include "MaterialData.h"
#include <algorithm>
#include <sstream>  // ✅ ADD THIS - needed for std::istream/std::ostream
#include <Qdebug>
#include <QFile>
#include <QTextStream>
#include <QString>
#include <vtkCell.h>
#include <vtkIdList.h>

namespace Model {

// ========== MaterialData Implementation ==========

MaterialData::MaterialData() {
  // Material ID 0 is reserved for "Not Used" (no entry in materials_ vector)
}

int MaterialData::addMaterial(const MaterialDefinition& material) {
  int newId = nextMaterialId_++;

  MaterialDefinition newMaterial = material;
  newMaterial.setId(newId);

  materials_.push_back(newMaterial);

  emit materialsChanged();  // ADD THIS

  return newId;
}

bool MaterialData::removeMaterial(int materialId) {
  if (materialId <= 0)
    return false; // Can't remove "Not Used"

  // Find material
  auto it = std::find_if(materials_.begin(), materials_.end(),
                         [materialId](const MaterialDefinition& mat) {
                           return mat.id() == materialId;
                         });

  if (it == materials_.end())
    return false;

  // Remove material
  materials_.erase(it);

  // Clear assignments to this material (cells become "Not Used")
  std::vector<long> cellsToRemove;
  for (const auto& [cellId, matId] : cellMaterialAssignments_) {
    if (matId == materialId) {
      cellsToRemove.push_back(cellId);
    }
  }

  for (long cellId : cellsToRemove) {
    cellMaterialAssignments_.erase(cellId);
  }
  emit materialsChanged(); 
  return true;
}



// ✅ ADD THIS ENTIRE METHOD:
bool MaterialData::updateMaterial(int materialId, const MaterialDefinition& updated) {
  if (materialId <= 0)
    return false;  // Can't update "Not Used"

  // Find material
  auto it = std::find_if(materials_.begin(), materials_.end(),
                         [materialId](const MaterialDefinition& mat) { return mat.id() == materialId; });

  if (it == materials_.end())
    return false;

  // Preserve the ID when updating
  MaterialDefinition updatedMat = updated;
  updatedMat.setId(materialId);

  // Update the material
  *it = updatedMat;

  emit materialsChanged();  // ✅ Signal emission

  return true;
}

MaterialDefinition* MaterialData::getMaterial(int id) {
  auto it = std::find_if(materials_.begin(), materials_.end(),
                         [id](const MaterialDefinition& mat) {
                           return mat.id() == id;
                         });

  return (it != materials_.end()) ? &(*it) : nullptr;
}

const MaterialDefinition* MaterialData::getMaterial(int id) const {
  auto it = std::find_if(materials_.begin(), materials_.end(),
                         [id](const MaterialDefinition& mat) {
                           return mat.id() == id;
                         });

  return (it != materials_.end()) ? &(*it) : nullptr;
}

void MaterialData::clearMaterials() {
  materials_.clear();
  cellMaterialAssignments_.clear();
  nextMaterialId_ = 1;
  emit materialsChanged();  //
}

void MaterialData::assignMaterialToCell(long cellId, int materialId) {
    if (materialId == 0) {
      // Assigning "Not Used" - remove assignment
      cellMaterialAssignments_.erase(cellId);
    } else {
      cellMaterialAssignments_[cellId] = materialId;
    }
    // Note: Don't emit signal here - assignMaterialToCells will emit once for batch
}


void MaterialData::assignMaterialToCells(const std::vector<long>& cellIds, int materialId) {
  for (long cellId : cellIds) {
    assignMaterialToCell(cellId, materialId);
  }
  emit materialAssignmentsChanged();
}

int MaterialData::getCellMaterialId(long cellId) const {
  auto it = cellMaterialAssignments_.find(cellId);
  return (it != cellMaterialAssignments_.end()) ? it->second : 0;
}

void MaterialData::clearCellAssignments() {
  cellMaterialAssignments_.clear();
}

void MaterialData::removeCellAssignment(long cellId) {
  cellMaterialAssignments_.erase(cellId);
  emit materialAssignmentsChanged();
}

std::unordered_map<int, int> MaterialData::getMaterialUsageStatistics() const {
  std::unordered_map<int, int> stats;

  // Count cells for each material
  for (const auto& [cellId, materialId] : cellMaterialAssignments_) {
    stats[materialId]++;
  }

  return stats;
}

std::vector<long> MaterialData::getCellsWithMaterial(int materialId) const {
  std::vector<long> cells;

  for (const auto& [cellId, matId] : cellMaterialAssignments_) {
    if (matId == materialId) {
      cells.push_back(cellId);
    }
  }

  return cells;
}

int MaterialData::countCellsWithMaterial(int materialId) const {
  int count = 0;

  for (const auto& [cellId, matId] : cellMaterialAssignments_) {
    if (matId == materialId) {
      count++;
    }
  }

  return count;
}

bool MaterialData::isValid() const {
  // Check all materials are valid
  for (const auto& material : materials_) {
    if (!material.isValid()) {
      return false;
    }
  }

  // Check that assigned materials exist
  for (const auto& [cellId, materialId] : cellMaterialAssignments_) {
    if (materialId > 0 && getMaterial(materialId) == nullptr) {
      return false; // Assigned material doesn't exist
    }
  }

  return true;
}

std::string MaterialData::validationMessage() const {
  for (const auto& material : materials_) {
    if (!material.isValid()) {
      return "Material " + material.name() + ": " + material.validationMessage();
    }
  }

  for (const auto& [cellId, materialId] : cellMaterialAssignments_) {
    if (materialId > 0 && getMaterial(materialId) == nullptr) {
      return "Cell " + std::to_string(cellId) + " assigned to non-existent material " +
             std::to_string(materialId);
    }
  }

  return "Valid";
}

void MaterialData::serialize(std::ostream& out) const {
  // Write material count
  out << materials_.size() << "\n";

  // Write each material
  for (const auto& material : materials_) {
    material.serialize(out);
    out << "\n"; // Extra newline between materials
  }

  // Write cell assignments
  out << cellMaterialAssignments_.size() << "\n";
  for (const auto& [cellId, materialId] : cellMaterialAssignments_) {
    out << cellId << " " << materialId << "\n";
  }
}

bool MaterialData::deserialize(std::istream& in) {
  materials_.clear();
  cellMaterialAssignments_.clear();

  // Read material count
  size_t materialCount;
  in >> materialCount;
  if (in.fail())
    return false;

  // Read each material
  for (size_t i = 0; i < materialCount; ++i) {
    MaterialDefinition material;
    if (!material.deserialize(in)) {
      return false;
    }
    materials_.push_back(material);

    // Update next ID
    if (material.id() >= nextMaterialId_) {
      nextMaterialId_ = material.id() + 1;
    }
  }

  // Read cell assignments
  size_t assignmentCount;
  in >> assignmentCount;
  if (in.fail())
    return false;

  for (size_t i = 0; i < assignmentCount; ++i) {
    long cellId;
    int materialId;
    in >> cellId >> materialId;
    if (in.fail())
      return false;

    cellMaterialAssignments_[cellId] = materialId;
  }

  return true;
}

void MaterialData::initializeWithDefaultMaterial(int numCells) {
  // Only initialize materials if they don't exist yet
  // This allows materials to persist across grid changes

  if (materials_.empty()) {
    // First time initialization - create default materials

    // Create "Not_Used" material (ID 0) - gray color
    MaterialDefinition notUsed(0, "Not_Used");
    notUsed.setColor(QColor(128, 128, 128)); // Gray
    notUsed.setHomogeneous(true);
    materials_.push_back(notUsed);

    // Create default "Material1" (ID 1) - RED color
    MaterialDefinition defaultMat(1, "Material1");
    defaultMat.setColor(QColor(255, 0, 0)); // Red
    defaultMat.setKx(1.0e-5);
    defaultMat.setKy(1.0e-5);
    defaultMat.setKz(1.0e-6);
    defaultMat.setSpecificStorage(1.0e-5);
    defaultMat.setPorosity(0.3);
    defaultMat.setHomogeneous(true);
    defaultMat.setConstitutiveModel(ConstitutiveModel::VanGenuchten);
    materials_.push_back(defaultMat);

    // Set next ID to 2 (for next material to be added)
    nextMaterialId_ = 2;

    qDebug() << "MaterialData: Initialized with default materials";
    qDebug() << "  Materials count:" << materials_.size();
  }

  // Assign all cells to Material1 (ID 1) if we have cells
  if (numCells > 0) {
    cellMaterialAssignments_.clear();
    for (int i = 0; i < numCells; ++i) {
      cellMaterialAssignments_[i] = 1; // Assign to Material1
    }

    qDebug() << "MaterialData: Assigned" << numCells << "cells to Material1";
    qDebug() << "  Cell assignments:" << cellMaterialAssignments_.size();
  }
  emit materialsChanged();
  emit materialAssignmentsChanged();
}

bool MaterialData::exportElementFile(const std::string& filepath, vtkUnstructuredGrid* grid,
                                     std::string& errorMessage) const {
  if (!grid) {
    errorMessage = "Grid not initialized";
    return false;
  }

  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create element.dat";
    return false;
  }

  QTextStream out(&file);

  for (vtkIdType cellId = 0; cellId < grid->GetNumberOfCells(); ++cellId) {
    vtkCell* cell = grid->GetCell(cellId);
    vtkIdList* pointIds = cell->GetPointIds();

    // Get material ID (default to 1 if not assigned)
    int matId = 1;
    auto it = cellMaterialAssignments_.find(cellId);
    if (it != cellMaterialAssignments_.end()) {
      matId = it->second;
    }

    // Write 8 node IDs (1-based) + material ID
    for (vtkIdType i = 0; i < 8; ++i) {
      out << QString::number(pointIds->GetId(i) + 1).rightJustified(8);
    }
    out << QString::number(matId).rightJustified(8) << "\n";
  }

  return true;
}

bool MaterialData::exportMaterialFile(const std::string& filepath, bool hasTransport, std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create material.dat";
    return false;
  }

  QTextStream out(&file);
  out << materials_.size() << "\n";

  for (const auto& mat : materials_) {
    out << QString::number(mat.Kx(), 'E', 5).rightJustified(15) << "\n";
    out << QString::number(mat.Ky(), 'E', 5).rightJustified(15) << "\n";
    out << QString::number(mat.Kz(), 'E', 5).rightJustified(15) << "\n";
    out << QString::number(mat.specificStorage(), 'E', 5).rightJustified(15) << "\n";
    out << QString::number(mat.porosity(), 'E', 5).rightJustified(15) << "\n";
  }

  // Transport parameters
  if (hasTransport) {
    out << QString::number(0.0, 'E', 5).rightJustified(15) << "\n"; // Partitioning
    out << QString::number(0.0, 'E', 5).rightJustified(15) << "\n"; // Forward Rate
    out << QString::number(0.0, 'E', 5).rightJustified(15) << "\n"; // Backward Rate
    out << QString::number(0.0, 'E', 5).rightJustified(15) << "\n"; // Equilibrium
    out << QString::number(0.0, 'E', 5).rightJustified(15) << "\n"; // Decay
  }

  return true;
}


} // namespace Model
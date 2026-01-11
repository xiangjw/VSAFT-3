#pragma once

#include "ModelExport.h"
#include "MaterialDefinition.h"
#include <QObject> 
#include <vector>
#include <unordered_map>
#include <string>
#include <vtkUnstructuredGrid.h>

namespace Model {

/**
 * @brief Material database and assignment manager
 * 
 * Manages:
 * - Collection of material definitions
 * - Cell-to-material assignments
 * - Material ID 0 is reserved for "Not Used"
 */
class MODEL_EXPORT MaterialData : public QObject {
  Q_OBJECT
 public:
  MaterialData();
  ~MaterialData() override = default;

  // ========== Material Management ==========

  // Add new material (returns assigned ID)
  int addMaterial(const MaterialDefinition& material);

  // Remove material (cells assigned to it become "Not Used")
  bool removeMaterial(int materialId);
  // Update existing material (emits materialsChanged signal)
  bool updateMaterial(int materialId, const MaterialDefinition& updated);
  // Get material by ID
  MaterialDefinition* getMaterial(int id);
  const MaterialDefinition* getMaterial(int id) const;

  // Get all materials
  std::vector<MaterialDefinition>& getAllMaterials() { return materials_; }
  const std::vector<MaterialDefinition>& getAllMaterials() const { return materials_; }

  // Get material count (excluding "Not Used")
  int materialCount() const { return static_cast<int>(materials_.size()); }

  // Clear all materials()
  void clearMaterials();

  // ========== Cell Assignment ==========

  // Assign material to cell
  void assignMaterialToCell(long cellId, int materialId);

  // Assign material to multiple cells
  void assignMaterialToCells(const std::vector<long>& cellIds, int materialId);

  // Get material ID for cell (returns 0 if not assigned)
  int getCellMaterialId(long cellId) const;

  // Get all cell assignments
  const std::unordered_map<long, int>& getAllCellAssignments() const {
    return cellMaterialAssignments_;
  }

  // Clear cell assignments
  void clearCellAssignments();

  // Remove assignment for specific cell
  void removeCellAssignment(long cellId);

  // ========== Statistics ==========

  // Get number of cells assigned to each material
  std::unordered_map<int, int> getMaterialUsageStatistics() const;

  // Get cells assigned to specific material
  std::vector<long> getCellsWithMaterial(int materialId) const;

  // Count cells with specific material
  int countCellsWithMaterial(int materialId) const;

  // ========== Validation ==========
  bool isValid() const;
  std::string validationMessage() const;

  // ========== Serialization ==========
  void serialize(std::ostream& out) const;
  bool deserialize(std::istream& in);
  /**
   * @brief Initialize with default materials
   * Creates "Not_Used" (ID 0) and "Material1" (ID 1, red)
   * Assigns all cells to Material1
   * @param numCells Total number of cells in grid
   */
  void initializeWithDefaultMaterial(int numCells);
  bool exportElementFile(const std::string& filepath, vtkUnstructuredGrid* grid, std::string& errorMessage) const;
  bool exportMaterialFile(const std::string& filepath, bool hasTransport, std::string& errorMessage) const;

signals:
  /**
   * @brief Emitted when materials are added, removed, or modified
   * Observers should refresh their material lists/views
   */
  void materialsChanged();
 /**
   * @brief Emitted when cell-to-material assignments change
   * Triggers: Usage count update only (NOT legend/colors)
   */
  void materialAssignmentsChanged();

 private:
  std::vector<MaterialDefinition> materials_;
  std::unordered_map<long, int> cellMaterialAssignments_; // cellId -> materialId
  int nextMaterialId_{1}; // ID 0 is reserved for "Not Used"

  // Update material IDs after removal
  void compactMaterialIds();

};

} // namespace Model
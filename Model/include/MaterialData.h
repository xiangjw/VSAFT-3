#pragma once

#include "ModelExport.h"
#include "MaterialDefinition.h"
#include "HydroProperties.h"
#include <QObject>
#include <functional>
#include <optional>
#include <vector>
#include <unordered_map>
#include <string>
#include <vtkUnstructuredGrid.h>

namespace Model {

class SimulationMesh;

/**
 * @brief Material database and assignment manager
 * 
 * Manages:
 * - Collection of material definitions
 * - Cell-to-material assignments
 * - Random field generation and caching
 * - Material ID 0 is reserved for "Not Used"
 */
class MODEL_EXPORT MaterialData : public QObject {
  Q_OBJECT

public:
  static constexpr int kDefaultMaterialId = 1;

  void swapData(MaterialData& other) noexcept;
  MaterialData();
  ~MaterialData() override = default;

  // ========== Material Management ==========

  // Add new material (returns assigned ID)
  int addMaterial(const MaterialDefinition& material);
  int nextMaterialId() const { return nextMaterialId_; }
  void restoreNextMaterialId(int id) { nextMaterialId_ = id; }

  // Remove material (cells assigned to it become "Not Used")
  bool removeMaterial(int materialId);
  /** The base-grid inputs of a random field: dimensions, and the first spacing of each axis as the uniform spacing. */
  struct FieldGrid {
    int nx, ny, nz;
    double dx, dy, dz;  ///< 0 when an axis has no spacing; generation then refuses the grid
    /** The one rule for a grid that can hold a field: cells and a positive spacing on every axis. */
    bool usable() const { return nx > 0 && ny > 0 && nz > 0 && dx > 0.0 && dy > 0.0 && dz > 0.0; }
  };
  // Update existing material (emits materialsChanged signal). With no grid, or one that is not usable, the fields of
  // changed random properties are dropped instead of generated; the update still succeeds.
  bool updateMaterial(int materialId, const MaterialDefinition& updated,
                      const std::optional<FieldGrid>& grid = std::nullopt);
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

  // For deserialization: add material with its existing ID preserved
  void directAddMaterial(const MaterialDefinition& mat);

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
  void swapCellAssignments(std::unordered_map<long, int>& assignments) noexcept {
    cellMaterialAssignments_.swap(assignments);
  }

  // The generated random fields, copied out and put back whole. A reload rebuilds them from the file, which is not
  // the same data when the open project's fields were generated or edited after loading.
  class RandomFieldState;
  RandomFieldState saveRandomFields() const;
  void restoreRandomFields(RandomFieldState state);
  struct CachedRandomField {
    int materialId;
    HydroProperty property;
    std::vector<double> values;
  };
  std::vector<CachedRandomField> cachedRandomFields() const;
  bool setCachedRandomFields(const std::vector<CachedRandomField>& fields);

  // ========== Random Field Generation ==========

  /**
 * @brief Generate random field for a single property of a material
 * @param materialId Material ID
 * @param property Property to generate
 * @param nx, ny, nz Grid dimensions
 * @param dx, dy, dz Uniform grid spacing (meters)
 * @return True if successful
 */
  bool generateRandomFieldForSingleProperty(int materialId, HydroProperty property,
                                            int nx, int ny, int nz,
                                            double dx, double dy, double dz);
  /**
   * @brief The one rule for "this property has a random field": non-homogeneous, random, variance above zero.
   * It does not depend on the model type or the Estimate flag, so a field exists whatever the run kind.
   * getCellPropertyValue decides whether to use it (an estimated property uses its mean in an inverse run).
   */
  static bool needsRandomField(const MaterialDefinition& material, HydroProperty property) {
    const RandomValue& value = material.getProperty(property);
    return !material.isHomogeneous() && value.isRandom && value.variance > 0.0;
  }
  /** The one place that picks the field inputs from a grid. Uniform spacing is assumed (base grid TODO). */
  static FieldGrid fieldGridFor(int nx, int ny, int nz, const std::vector<double>& xSpacing,
                                const std::vector<double>& ySpacing, const std::vector<double>& zSpacing);
  /**
   * @brief Generate a field for every property of every material that needsRandomField, on this grid.
   * @return The number of fields generated, or nullopt when one could not be (for example a grid without spacing).
   * Callers decide whether to regenerate at all (saved fields, uninitialised grid) and how to report failure.
   * A grid that cannot hold a field fails before any field is generated, leaving the cache unchanged; a later
   * generation failure keeps the fields made before it. A grid is checked only when some field needs it.
   */
  std::optional<int> regenerateAllRandomFields(const FieldGrid& grid);
  /**
   * @brief Get property value for a cell (includes random field if applicable)
   * @param cellId Cell index
   * @param materialId Material ID for this cell
   * @param property Hydraulic property
   * @param isInverseProblem Whether this is inverse problem
   * @return Property value (mean or mean + random component)
   * @note Inverse export intentionally writes means only: the solver estimates the parameters
   *       from measured water levels. See docs/SIMULATION_INPUT.md.
   */
  double getCellPropertyValue(int cellId, int materialId, HydroProperty property, bool isInverseProblem) const;

  /**
   * @brief Get all property values for a cell
   * @param cellId Cell index
   * @param materialId Material ID for this cell
   * @param isInverseProblem Whether this is inverse problem
   * @return HydroPropertySet with all property values
   */
  HydroPropertySet getCellProperties(int cellId, int materialId, bool isInverseProblem) const;

  /**
   * @brief Clear random field cache for specific material
   * Called when material spatial parameters change
   * @param materialId Material ID
   */
  void clearRandomFieldsForMaterial(int materialId);

  /**
   * @brief Clear all random field caches
   * Called when grid dimensions change
   */
  void clearAllRandomFields();

  /**
   * @brief Check if random fields need regeneration due to domain size change
   * @param nx Grid dimension X
   * @param ny Grid dimension Y
   * @param nz Grid dimension Z
   * @return true if domain size has changed
   */
  bool hasDomainSizeChanged(int nx, int ny, int nz) const;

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

  /**
   * @brief Initialize with default materials
   * Creates "Not_Used" (ID 0) and "Material1" (ID 1, red)
   * Assigns all cells to Material1
   * @param numCells Total number of cells in grid
   */
  void initializeWithDefaultMaterial(int numCells);

  // Distinct definitions in Material order for Simulation input validation.
  std::vector<const MaterialDefinition*> representedSimulationMaterials(const SimulationMesh& mesh,
                                                                         bool inverse) const;

  struct SimulationMaterialRows {
    std::vector<const MaterialDefinition*> rows;
    std::vector<vtkIdType> cellRowNumbers;
    std::vector<HydroPropertySet> values; // per row; empty = use each definition's mean
  };

  // True if a represented material has a random field in effect (forward run).
  bool hasRandomFieldInMesh(const SimulationMesh& mesh) const;

  // The export layout. The inverse solver always needs one row per cell (nmat == nelem). A forward run reads only
  // material.dat, so it takes one row per cell only when it has a random field or a per-cell override.
  // Both callbacks are required; an empty one throws std::invalid_argument. cellHasOverride reports a grid cell's override (GridData owns
  // those); cellValues supplies the realized values of each row, by grid cell id, and is used only for per-cell
  // rows of a heterogeneous run. Solver rule: docs/SIMULATION_INPUT.md.
  SimulationMaterialRows simulationMaterialRows(
      const SimulationMesh& mesh, bool isForward,
      const std::function<bool(vtkIdType)>& cellHasOverride,
      const std::function<HydroPropertySet(vtkIdType)>& cellValues) const;
  bool exportElementFile(const std::string& filepath, vtkUnstructuredGrid* grid, const SimulationMesh& mesh,
                         const SimulationMaterialRows& materials, std::string& errorMessage) const;
  bool exportMaterialFile(const std::string& filepath, bool hasTransport,
                          const SimulationMaterialRows& materials, std::string& errorMessage) const;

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

  // ========== Random Field Cache ==========

  /**
   * @brief Key for caching random field values
   */
  struct RandomFieldKey {
    int materialId;
    HydroProperty property;

    bool operator==(const RandomFieldKey& other) const {
      return materialId == other.materialId && property == other.property;
    }
  };

  /**
   * @brief Hash function for RandomFieldKey
   */
  struct RandomFieldKeyHash {
    std::size_t operator()(const RandomFieldKey& key) const {
      return std::hash<int>()(key.materialId) ^ std::hash<int>()(static_cast<int>(key.property)) << 1;
    }
  };

  /**
   * @brief Domain size tracking
   */
  struct DomainSize {
    int nx{0};
    int ny{0};
    int nz{0};
  };

  /**
   * @brief Cache of normalized random field values (zero-mean)
   * Key: (materialId, property)
   * Value: vector of normalized random values for entire grid
   * Actual value = material.mean + cachedValue
   */
  std::unordered_map<RandomFieldKey, std::vector<double>, RandomFieldKeyHash> randomFieldCache_;

  /**
   * @brief Last domain size for which random fields were generated
   */
  DomainSize cachedDomainSize_;

public:
  class RandomFieldState {
    friend class MaterialData;
  public:
    size_t retainedBytes() const {
      size_t bytes = sizeof(*this);
      for (const auto& [key, values] : cache_) {
        bytes += sizeof(std::pair<const RandomFieldKey, std::vector<double>>) + 2 * sizeof(void*) +
                 values.capacity() * sizeof(double);
      }
      return bytes;
    }
  private:
    std::unordered_map<RandomFieldKey, std::vector<double>, RandomFieldKeyHash> cache_;
    DomainSize size_;
  };

private:

  /// @brief Generate random field for a single property
 /// @param property Property to generate field for
 /// @param randomValue Random value parameters
 /// @param nx, ny, nz Grid dimensions
 /// @param dx, dy, dz Uniform grid spacing (meters)
 /// @return Normalized lognormal field in ln-space
  static std::vector<double> generateRandomFieldForProperty(HydroProperty property,
                                                            const RandomValue& randomValue,
                                                            int nx, int ny, int nz,
                                                            double dx, double dy, double dz);
  /// Generate a field per property on the grid; false when the grid is unusable (before any field) or one
  /// generation fails (the properties after it are skipped).
  bool generateFieldsOnGrid(int materialId, const std::vector<HydroProperty>& props, const FieldGrid& grid);
};

} // namespace Model

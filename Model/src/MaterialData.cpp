#include "MaterialData.h"
#include "HydroProperties.h"
#include "SimulationMesh.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_set>
#include <QFile>
#include <QTextStream>
#include "SimulationFileWrite.h"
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

  emit materialsChanged(); // ADD THIS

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


bool MaterialData::updateMaterial(const int materialId, const MaterialDefinition& updated, const bool gridExists,
                                  [[maybe_unused]] bool isInverseProblem, const int nx, const int ny, const int nz,
                                  const double dx, const double dy,
                                  const double dz) {
  auto* materialPtr = getMaterial(materialId);
  if (!materialPtr) {
    return false;
  }

  MaterialDefinition oldMaterial = *materialPtr;

  std::vector<HydroProperty> propsNeedingRegeneration;

  // PROPERTY-LEVEL VALIDATION
  if (gridExists && !updated.isHomogeneous()) {
    for (int i = 0; i < HYDRO_PROPERTY_COUNT; ++i) {
      auto prop = static_cast<HydroProperty>(i);
      const RandomValue& oldRV = oldMaterial.getProperty(prop);
      const RandomValue& newRV = updated.getProperty(prop);

      const bool oldNeedsField = needsRandomField(oldMaterial, prop);
      const bool newNeedsField = needsRandomField(updated, prop);

      if (newNeedsField) {
        bool parametersChanged =
            oldRV.seed != newRV.seed || oldRV.covarianceType != newRV.covarianceType ||
            oldRV.correlationScaleX != newRV.correlationScaleX || oldRV.correlationScaleY != newRV.correlationScaleY ||
            oldRV.correlationScaleZ != newRV.correlationScaleZ || oldRV.variance != newRV.variance ||
            oldRV.mean != newRV.mean;

        // Older files saved no field for Estimate properties, so a missing cache also needs generating
        bool becameRandom = !oldNeedsField || !randomFieldCache_.count(RandomFieldKey{materialId, prop});

        if (becameRandom || parametersChanged) {
          propsNeedingRegeneration.push_back(prop);
        }
      } else if (oldNeedsField && !newNeedsField) {
        RandomFieldKey key{materialId, prop};
        randomFieldCache_.erase(key);
      }
    }
  } else if (!updated.isHomogeneous() && oldMaterial.isHomogeneous()) {
    // Material became non-homogeneous - mark all random properties for generation
    for (int i = 0; i < HYDRO_PROPERTY_COUNT; ++i) {
      auto prop = static_cast<HydroProperty>(i);

      if (needsRandomField(updated, prop)) {
        propsNeedingRegeneration.push_back(prop);
      }
    }
  } else if (updated.isHomogeneous() && !oldMaterial.isHomogeneous()) {
    clearRandomFieldsForMaterial(materialId);
  }

  // ✅ Update the material FIRST
  *materialPtr = updated;
  materialPtr->setId(materialId);

  emit materialsChanged();

  // ✅ Generate ONLY the specific properties that need it
  // NOTE: nx, ny, nz are BASE grid dimensions (ignoring refinement)
  // dx, dy, dz are BASE grid UNIFORM spacing values (ignoring refinement)
  if (!propsNeedingRegeneration.empty() && gridExists && nx > 0 && ny > 0 && nz > 0 && dx > 0.0 && dy > 0.0 &&
      dz > 0.0) {
    for (HydroProperty prop : propsNeedingRegeneration) {
      // Pass BASE grid uniform spacing (not refined)
      generateRandomFieldForSingleProperty(materialId, prop, nx, ny, nz, dx, dy, dz);
    }
  } else if (!propsNeedingRegeneration.empty()) {
    // Grid info not provided, just clear cache
    for (HydroProperty prop : propsNeedingRegeneration) {
      RandomFieldKey key{materialId, prop};
      randomFieldCache_.erase(key);
    }
  }
  return true;
}

MaterialDefinition* MaterialData::getMaterial(int id) {
  auto it = std::find_if(materials_.begin(), materials_.end(),
                         [id](const MaterialDefinition& mat) {
                           return mat.id() == id;
                         });

  return it != materials_.end() ? &*it : nullptr;
}

const MaterialDefinition* MaterialData::getMaterial(int id) const {
  auto it = std::find_if(materials_.begin(), materials_.end(),
                         [id](const MaterialDefinition& mat) {
                           return mat.id() == id;
                         });

  return it != materials_.end() ? &*it : nullptr;
}

void MaterialData::clearMaterials() {
  materials_.clear();
  clearAllRandomFields(); // ✅ Clear random fields when clearing materials
  nextMaterialId_ = 1;
  emit materialsChanged(); //
}

void MaterialData::directAddMaterial(const MaterialDefinition& mat) {
  materials_.push_back(mat);
  nextMaterialId_ = std::max(nextMaterialId_, mat.id() + 1);
}

void MaterialData::assignMaterialToCell(const long cellId, const int materialId) {
  if (materialId == 0) {
    // Assigning "Not Used" - remove assignment
    cellMaterialAssignments_.erase(cellId);
  } else {
    cellMaterialAssignments_[cellId] = materialId;
  }
  // Note: Don't emit signal here - assignMaterialToCells will emit once for batch
}


void MaterialData::assignMaterialToCells(const std::vector<long>& cellIds, const int materialId) {
  for (long cellId : cellIds) {
    assignMaterialToCell(cellId, materialId);
  }
  emit materialAssignmentsChanged();
}

int MaterialData::getCellMaterialId(const long cellId) const {
  auto it = cellMaterialAssignments_.find(cellId);
  return it != cellMaterialAssignments_.end() ? it->second : 0;
}

void MaterialData::clearCellAssignments() {
  cellMaterialAssignments_.clear();
}

std::unordered_map<int, int> MaterialData::getMaterialUsageStatistics() const {
  std::unordered_map<int, int> stats;

  // Count cells for each material
  for (const auto& [cellId, materialId] : cellMaterialAssignments_) {
    stats[materialId]++;
  }

  return stats;
}

std::vector<long> MaterialData::getCellsWithMaterial(const int materialId) const {
  std::vector<long> cells;

  for (const auto& [cellId, matId] : cellMaterialAssignments_) {
    if (matId == materialId) {
      cells.push_back(cellId);
    }
  }

  return cells;
}

int MaterialData::countCellsWithMaterial(const int materialId) const {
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
    MaterialDefinition defaultMat(kDefaultMaterialId, "Material1");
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
  }

  // Assign all cells to Material1 (ID 1) if we have cells
  if (numCells > 0) {
    cellMaterialAssignments_.clear();
    for (int i = 0; i < numCells; ++i) {
      cellMaterialAssignments_[i] = kDefaultMaterialId;
    }
  }
  emit materialsChanged();
  emit materialAssignmentsChanged();
}

std::vector<const MaterialDefinition*> MaterialData::representedSimulationMaterials(
    const SimulationMesh& mesh, const bool inverse) const {
  std::unordered_set<int> activeMaterialIds;
  if (inverse) {
    for (const auto cell : mesh.cells()) {
      activeMaterialIds.insert(getCellMaterialId(cell));
    }
  }

  std::vector<const MaterialDefinition*> result;
  for (const auto& material : materials_) {
    if (material.id() == 0) continue;
    // Inverse export resolves each ID to its first definition through getMaterial().
    if (inverse && activeMaterialIds.erase(material.id()) == 0) continue;
    result.push_back(&material);
  }
  return result;
}

bool MaterialData::hasRandomFieldInMesh(const SimulationMesh& mesh) const {
  for (const auto* material : representedSimulationMaterials(mesh, true)) {
    for (int i = 0; i < HYDRO_PROPERTY_COUNT; ++i)
      if (needsRandomField(*material, static_cast<HydroProperty>(i))) return true;
  }
  return false;
}

MaterialData::SimulationMaterialRows MaterialData::simulationMaterialRows(
    const SimulationMesh& mesh, const bool isForward, const std::function<bool(vtkIdType)>& cellHasOverride,
    const std::function<HydroPropertySet(vtkIdType)>& cellValues) const {
  if (!cellHasOverride || !cellValues) throw std::invalid_argument("simulationMaterialRows needs both callbacks");
  const bool heterogeneous =
      isForward && (hasRandomFieldInMesh(mesh) || std::ranges::any_of(mesh.cells(), cellHasOverride));
  const bool perElement = !isForward || heterogeneous;
  SimulationMaterialRows result;
  result.cellRowNumbers.reserve(mesh.cells().size());
  if (perElement) {
    result.rows.reserve(mesh.cells().size());
    std::unordered_map<int, const MaterialDefinition*> represented;
    for (const auto* material : representedSimulationMaterials(mesh, true))
      represented.emplace(material->id(), material);
    for (const auto cell : mesh.cells()) {
      const int id = getCellMaterialId(cell);
      const auto found = represented.find(id);
      result.rows.push_back(found == represented.end() ? getMaterial(id) : found->second);
      result.cellRowNumbers.push_back(static_cast<vtkIdType>(result.rows.size()));
      if (heterogeneous) result.values.push_back(cellValues(cell));
    }
  } else {
    std::unordered_map<int, vtkIdType> materialNumbers;
    for (const auto* material : representedSimulationMaterials(mesh, false)) {
      result.rows.push_back(material);
      materialNumbers.emplace(material->id(), static_cast<vtkIdType>(result.rows.size()));
    }
    for (const auto cell : mesh.cells()) {
      result.cellRowNumbers.push_back(materialNumbers.at(getCellMaterialId(cell)));
    }
  }
  return result;
}

bool MaterialData::exportElementFile(const std::string& filepath, vtkUnstructuredGrid* grid,
                                     const SimulationMesh& mesh, const SimulationMaterialRows& materials,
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

  vtkIdType elementNumber = 0;
  for (const auto cellId : mesh.cells()) {
    vtkCell* cell = grid->GetCell(cellId);
    vtkIdList* pointIds = cell->GetPointIds();

    const auto matId = materials.cellRowNumbers[elementNumber];
    ++elementNumber;

    // Solver row: element id, 8 node ids (1-based), material id, then two flags the solver expects (0, 1).
    out << QString::number(elementNumber).rightJustified(12);
    // The solver measures W2 = y(5) - y(1) and W3 = z(4) - z(1), so it wants the x-z face first, then the y offset;
    // that is VTK hexahedron points 0 1 5 4 3 2 6 7 (a VTK order gives volume 0 and a NaN matrix).
    static constexpr int kSolverOrder[8] = {0, 1, 5, 4, 3, 2, 6, 7};
    for (const int i : kSolverOrder) {
      out << QString::number(mesh.nodeNumber(pointIds->GetId(i))).rightJustified(12);
    }
    out << QString::number(matId).rightJustified(12) << " 0 1\n";
  }

  return finishSimulationFile(out, file, errorMessage);
}

bool MaterialData::exportMaterialFile(const std::string& filepath, const bool hasTransport,
                                      const SimulationMaterialRows& materials,
                                      std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create material.dat";
    return false;
  }

  QTextStream out(&file);
  const auto& rows = materials.rows;
  out << rows.size() << "\n";

  // SLE3D reads the material table as blocks, each with one row per material, in this order.
  const auto block = [&](const std::vector<HydroProperty>& columns, const char* suffix = "") {
    for (size_t row = 0; row < rows.size(); ++row) {
      for (const auto property : columns) {
        const double value = materials.values.empty() ? rows[row]->getPropertyValue(property)
                                                      : materials.values[row].getValue(property);
        out << QString::number(value, 'E', 8).rightJustified(16);
      }
      out << suffix << "\n";
    }
  };
  using P = HydroProperty;
  block({P::Kx, P::Ky, P::Kz, P::Porosity, P::Ss});
  block({P::AlphaX, P::BetaX, P::AlphaY, P::BetaY, P::AlphaZ, P::BetaZ}, "               1"); // idm = 1
  block({P::AlphaM, P::BetaM, P::SaturatedContent, P::ResidualContent});

  if (hasTransport) {
    block({P::Longitudinal, P::Transverse, P::Diffusion, P::BulkDensity});
    out << "0\n0\n0\n0\n0\n"; // particoef, ak1, ak2, ak3, vlamda
  }

  return finishSimulationFile(out, file, errorMessage);
}

// Generate random field for a SINGLE property of a SINGLE material
bool MaterialData::generateRandomFieldForSingleProperty(const int materialId, const HydroProperty property,
                                                        const int nx, const int ny, const int nz,
                                                        const double dx, const double dy, const double dz) {
  // ✅ Changed to double
  const MaterialDefinition* material = getMaterial(materialId);
  if (!material || material->isHomogeneous()) {
    return false;
  }

  const RandomValue& rv = material->getProperty(property);

  // Basic validation
  if (!rv.isRandom || rv.variance <= 0.0) {
    return false;
  }
  // No cells or no spacing: there is no grid for a field to live on
  if (nx <= 0 || ny <= 0 || nz <= 0 || !(dx > 0.0) || !(dy > 0.0) || !(dz > 0.0)) {
    return false;
  }

  // Clear old cache and generate new field
  RandomFieldKey key{materialId, property};
  randomFieldCache_.erase(key);

  // ✅ Generate field with base grid spacing (NOT refined)
  std::vector<double> lognormalField = generateRandomFieldForProperty(property, rv, nx, ny, nz, dx, dy, dz);

  randomFieldCache_[key] = std::move(lognormalField);

  return true;
}

std::optional<int> MaterialData::regenerateAllRandomFields(const FieldGrid& grid) {
  // The grid is the only input shared by every field: reject it before the first field, so a bad grid changes nothing.
  // A grid that no field needs is never checked.
  const bool gridUsable =
      grid.nx > 0 && grid.ny > 0 && grid.nz > 0 && grid.dx > 0.0 && grid.dy > 0.0 && grid.dz > 0.0;
  int generated = 0;
  for (const auto& material : getAllMaterials()) {
    for (int index = 0; index < HYDRO_PROPERTY_COUNT; ++index) {
      const auto property = static_cast<HydroProperty>(index);
      if (!needsRandomField(material, property)) continue;
      if (!gridUsable || !generateRandomFieldForSingleProperty(material.id(), property, grid.nx, grid.ny, grid.nz, grid.dx, grid.dy,
                                                grid.dz)) {
        return std::nullopt;
      }
      ++generated;
    }
  }
  return generated;
}


double MaterialData::getCellPropertyValue(const int cellId, const int materialId, const HydroProperty property,
                                          const bool isInverseProblem) const {
  const MaterialDefinition* material = getMaterial(materialId);
  if (!material) {
    return 0.0;
  }

  const RandomValue& rv = material->getProperty(property);
  double value = rv.mean; // Default to mean

  // Check if we should use random field
  if (needsRandomField(*material, property)) {
    const bool isEstimated = isInverseProblem && material->isPropertyEstimated(property);

    if (!isEstimated) {
      // Use cached random field value
      RandomFieldKey key{materialId, property};
      auto it = randomFieldCache_.find(key);
      if (it != randomFieldCache_.end()) {
        const std::vector<double>& normalizedLnField = it->second;
        if (cellId < static_cast<int>(normalizedLnField.size())) {
          // ✅ CORRECT: Transform normalized ln-value to actual value
          // actualValue = mean * exp(normalizedLnValue)
          double normalizedLnValue = normalizedLnField[cellId];
          value = rv.mean * std::exp(normalizedLnValue);
        }
      }
    }
  }

  return value;
}

HydroPropertySet MaterialData::getCellProperties(const int cellId, const int materialId,
                                                 const bool isInverseProblem) const {
  HydroPropertySet props;

  for (int i = 0; i < HYDRO_PROPERTY_COUNT; ++i) {
    auto prop = static_cast<HydroProperty>(i);
    double value = getCellPropertyValue(cellId, materialId, prop, isInverseProblem);
    props.setValue(prop, value);
  }

  return props;
}

void MaterialData::clearRandomFieldsForMaterial(const int materialId) {
  auto it = randomFieldCache_.begin();
  while (it != randomFieldCache_.end()) {
    if (it->first.materialId == materialId) {
      it = randomFieldCache_.erase(it);
    } else {
      ++it;
    }
  }
}

void MaterialData::clearAllRandomFields() {
  randomFieldCache_.clear();
}

void MaterialData::swapData(MaterialData& other) noexcept {
  using std::swap;
  materials_.swap(other.materials_);
  cellMaterialAssignments_.swap(other.cellMaterialAssignments_);
  swap(nextMaterialId_, other.nextMaterialId_);
  randomFieldCache_.swap(other.randomFieldCache_);
  swap(cachedDomainSize_, other.cachedDomainSize_);
}

MaterialData::RandomFieldState MaterialData::saveRandomFields() const {
  RandomFieldState state;
  state.cache_ = randomFieldCache_;
  state.size_ = cachedDomainSize_;
  return state;
}

std::vector<MaterialData::CachedRandomField> MaterialData::cachedRandomFields() const {
  std::vector<CachedRandomField> fields;
  fields.reserve(randomFieldCache_.size());
  for (const auto& [key, values] : randomFieldCache_)
    fields.push_back({key.materialId, key.property, values});
  std::sort(fields.begin(), fields.end(), [](const auto& left, const auto& right) {
    return std::pair(left.materialId, left.property) < std::pair(right.materialId, right.property);
  });
  return fields;
}

bool MaterialData::setCachedRandomFields(const std::vector<CachedRandomField>& fields) {
  decltype(randomFieldCache_) cache;
  for (const auto& field : fields) {
    if (!getMaterial(field.materialId) || static_cast<int>(field.property) < 0 ||
        static_cast<int>(field.property) >= HYDRO_PROPERTY_COUNT ||
        !std::all_of(field.values.begin(), field.values.end(), [](double value) { return std::isfinite(value); }) ||
        !cache.emplace(RandomFieldKey{field.materialId, field.property}, field.values).second) return false;
  }
  randomFieldCache_ = std::move(cache);
  return true;
}

void MaterialData::restoreRandomFields(RandomFieldState state) {
  randomFieldCache_ = std::move(state.cache_);
  cachedDomainSize_ = state.size_;
}

bool MaterialData::hasDomainSizeChanged(const int nx, const int ny, const int nz) const {
  return cachedDomainSize_.nx != nx ||
         cachedDomainSize_.ny != ny ||
         cachedDomainSize_.nz != nz;
}

std::vector<double> MaterialData::generateRandomFieldForProperty(const HydroProperty property,
                                                                 const RandomValue& randomValue,
                                                                 const int nx, const int ny, const int nz,
                                                                 const double dx, const double dy, const double dz) {
  // ✅ Changed to double
  // Safety check
  if (!randomValue.isRandom || randomValue.variance <= 0.0) {
    return std::vector<double>(nx * ny * nz, 0.0);
  }

  double mean = randomValue.mean;
  double variance = randomValue.variance;

  if (mean <= 0.0) {
    return std::vector<double>(nx * ny * nz, 0.0);
  }

  // ✅ Calculate coefficient of variation
  double cv = std::sqrt(variance) / mean;

  // ✅ Calculate NORMALIZED lognormal parameters
  double cv2 = cv * cv;
  double varLn = std::log(1.0 + cv2); // Variance in ln-space
  double meanLn = -0.5 * varLn; // Mean = 0 in ln-space (normalized)

  // ✅ Create RandomValue for NORMALIZED field
  RandomValue rvNormalized = randomValue;
  rvNormalized.mean = meanLn; // Normalized mean
  rvNormalized.variance = varLn; // Variance in ln-space
  rvNormalized.setProperty(property);

  // ✅ Generate NORMALIZED random field in ln-space using BASE grid spacing vectors
  std::vector<double> normalizedLnField = generateRandomField3D(nx, ny, nz, dx, dy, dz, rvNormalized);

  // ✅ Return normalized field (mean will be applied on retrieval)
  return normalizedLnField;
}

MaterialData::FieldGrid MaterialData::fieldGridFor(const int nx, const int ny, const int nz,
                                                   const std::vector<double>& xSpacing,
                                                   const std::vector<double>& ySpacing,
                                                   const std::vector<double>& zSpacing) {
  FieldGrid grid{nx, ny, nz, 0.0, 0.0, 0.0};
  if (!xSpacing.empty() && !ySpacing.empty() && !zSpacing.empty()) {
    grid.dx = xSpacing[0];
    grid.dy = ySpacing[0];
    grid.dz = zSpacing[0];
  }
  return grid;
}

bool MaterialData::needsRandomFieldRegeneration(const RandomValue& oldRV, const RandomValue& newRV) {
  // Regenerate only if spatial parameters changed (not mean/variance)
  return oldRV.seed != newRV.seed ||
         oldRV.covarianceType != newRV.covarianceType ||
         oldRV.correlationScaleX != newRV.correlationScaleX ||
         oldRV.correlationScaleY != newRV.correlationScaleY ||
         oldRV.correlationScaleZ != newRV.correlationScaleZ;
}

} // namespace Model

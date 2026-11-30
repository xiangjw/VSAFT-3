#include "ProjectManager.h"
#include "ProjectFile.h"
#include "CellPropertyRefresh.h"
#include "GridBuilder.h"
#include "GridData.h"
#include "MaterialData.h"
#include "BoundaryConditionData.h"
#include "TimeStepData.h"
#include "WellData.h"
#include "Stress.h"
#include "HardData.h"
#include <QDataStream>
#include <QIODevice>
#include <QSignalBlocker>
#include <algorithm>
#include <limits>
#include <new>
#include <numeric>
#include <optional>
#include <set>
#include <vtkUnstructuredGrid.h>
#if defined(Q_OS_WIN)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(Q_OS_UNIX)
#include <unistd.h>
#endif

using Model::GridData;
using Model::MaterialData;
using Model::MaterialDefinition;
using Model::BoundaryConditionData;
using Model::BoundaryCondition;
using Model::TimeStepData;
using Model::GridBuilder;

namespace Module {

// ========== Helper lambdas for time series ==========
namespace {
constexpr std::optional<double> Model::HardDataPoint::* kHardDataProperties[] = {
  &Model::HardDataPoint::hydraulicConductivityX, &Model::HardDataPoint::hydraulicConductivityY,
  &Model::HardDataPoint::hydraulicConductivityZ, &Model::HardDataPoint::porosity,
  &Model::HardDataPoint::specificStorage, &Model::HardDataPoint::alphaX, &Model::HardDataPoint::betaX,
  &Model::HardDataPoint::alphaY, &Model::HardDataPoint::betaY, &Model::HardDataPoint::alphaZ,
  &Model::HardDataPoint::betaZ, &Model::HardDataPoint::alphaM, &Model::HardDataPoint::betaM,
  &Model::HardDataPoint::saturatedContent, &Model::HardDataPoint::residualContent,
  &Model::HardDataPoint::longitudinalDispersivity, &Model::HardDataPoint::transverseDispersivity,
  &Model::HardDataPoint::diffusionCoefficient, &Model::HardDataPoint::bulkDensity,
  &Model::HardDataPoint::distributionCoefficient
};
constexpr int kHardDataPropertyCount = std::size(kHardDataProperties);

quint64 availableLoadMemory() {
#if defined(Q_OS_WIN)
  MEMORYSTATUSEX status{};
  status.dwLength = sizeof(status);
  return GlobalMemoryStatusEx(&status) ? status.ullAvailPhys : 0;
#elif defined(Q_OS_UNIX) && defined(_SC_AVPHYS_PAGES)
  const long pages = sysconf(_SC_AVPHYS_PAGES);
  const long pageSize = sysconf(_SC_PAGESIZE);
  return pages > 0 && pageSize > 0 ? quint64(pages) * quint64(pageSize) : 0;
#else
  return 0;
#endif
}


void writeTimeValues(QDataStream& ds, const std::vector<Model::TimeValue>& series) {
  ds << static_cast<qint32>(series.size());
  for (const auto& tv : series) {
    ds << tv.time << tv.value;
  }
}

// A damaged count must not loop past the data that is there: false unless `count` records of `recordBytes` remain.
bool countFits(const QDataStream& ds, const qint32 count, const qint64 recordBytes) {
  return ds.status() == QDataStream::Ok && count >= 0 && ds.device() &&
         static_cast<qint64>(count) * recordBytes <= ds.device()->bytesAvailable();
}

bool readTimeValues(QDataStream& ds, std::vector<Model::TimeValue>& series) {
  qint32 count;
  ds >> count;
  if (count < 0 || ds.status() != QDataStream::Ok)
    return false;
  // A damaged count must not reserve or loop past the data that is there: each entry is two doubles.
  const qint64 available = ds.device() ? ds.device()->bytesAvailable() : 0;
  if (static_cast<qint64>(count) * 16 > available)
    return false;
  series.clear();
  series.reserve(count);
  for (qint32 i = 0; i < count; ++i) {
    double t, v;
    ds >> t >> v;
    if (ds.status() != QDataStream::Ok)
      return false;
    series.push_back({t, v});
  }
  return true;
}

// Optional trailing section of the project body: initial conditions. Absent when they are the defaults, so files
// without it (every file written before it existed) load with default initial conditions.
constexpr int kStateFieldCount = 6;

void writeState(QDataStream& ds, const Model::State& state) {
  const std::optional<double> fields[kStateFieldCount] = {state.head(), state.flux(), state.pressureHead(),
                                                          state.waterContent(), state.concentration(),
                                                          state.soluteFlux()};
  quint8 mask = 0;
  for (int i = 0; i < kStateFieldCount; ++i) {
    if (fields[i]) mask |= static_cast<quint8>(1 << i);
  }
  ds << mask;
  for (const auto& field : fields) {
    if (field) ds << *field;
  }
}

bool readState(QDataStream& ds, Model::State& state) {
  quint8 mask;
  ds >> mask;
  if (ds.status() != QDataStream::Ok || mask >> kStateFieldCount) return false;
  double value = 0;
  const auto next = [&](const int bit) { return mask & (1 << bit) ? (ds >> value, true) : false; };
  if (next(0)) state.setHead(value);
  if (next(1)) state.setFlux(value);
  if (next(2)) state.setPressureHead(value);
  if (next(3)) state.setWaterContent(value);
  if (next(4)) state.setConcentration(value);
  if (next(5)) state.setSoluteFlux(value);
  return ds.status() == QDataStream::Ok;
}

// Cells along one axis after refinement (level 0 = unrefined), as the writer's refinement arrays record it.
qint64 refinedCells(const qint32 layers, const std::vector<unsigned char>& refinement) {
  qint64 cells = 0;
  for (qint32 i = 0; i < layers; ++i) {
    cells += i < static_cast<qint32>(refinement.size()) && refinement[i] > 1 ? refinement[i] : 1;
  }
  return cells;
}

} // namespace

void ProjectManager::writeToStream(QDataStream& ds) const {
  // ---- 1. Grid ----
  quint8 hasGrid = gridData_->isInitialized() ? 1 : 0;
  ds << hasGrid;
  if (hasGrid) {
    ds << gridData_->nx()
        << gridData_->ny()
        << gridData_->nz();
    ds << gridData_->originX() << gridData_->originY() << gridData_->originZ();

    const auto& xs = gridData_->xSpacing();
    const auto& ys = gridData_->ySpacing();
    const auto& zs = gridData_->zSpacing();
    ds << static_cast<qint32>(xs.size());
    for (double v : xs)
      ds << v;
    ds << static_cast<qint32>(ys.size());
    for (double v : ys)
      ds << v;
    ds << static_cast<qint32>(zs.size());
    for (double v : zs)
      ds << v;

    const auto& xr = gridData_->xRefinement();
    const auto& yr = gridData_->yRefinement();
    const auto& zr = gridData_->zRefinement();
    ds << static_cast<qint32>(xr.size());
    for (unsigned char b : xr)
      ds << b;
    ds << static_cast<qint32>(yr.size());
    for (unsigned char b : yr)
      ds << b;
    ds << static_cast<qint32>(zr.size());
    for (unsigned char b : zr)
      ds << b;

    const auto& cellMats = gridData_->getCellMaterialAssignments();
    ds << static_cast<qint32>(cellMats.size());
    for (int m : cellMats)
      ds << m;
  }

  // ---- 2. Materials ----
  const auto& materials = materialData_->getAllMaterials();
  ds << static_cast<qint32>(materials.size());
  for (const auto& mat : materials) {
    ds << mat.id();
    ds << QString::fromStdString(mat.name());
    const QColor& col = mat.color();
    ds << col.red() << col.green() << col.blue() << col.alpha();
    ds << static_cast<quint8>(mat.isHomogeneous() ? 1 : 0);
    ds << static_cast<int>(mat.constitutiveModel());

    const auto& props = mat.properties();
    ds << static_cast<qint32>(props.size());
    for (const auto& [propKey, rv] : props) {
      ds << static_cast<int>(propKey);
      ds << static_cast<quint8>(rv.isRandom ? 1 : 0);
      ds << rv.mean;
      if (rv.isRandom) {
        ds << rv.variance << rv.seed;
        ds << static_cast<int>(rv.covarianceType);
        ds << rv.correlationScaleX << rv.correlationScaleY << rv.correlationScaleZ;
      }
    }

    const auto& flags = mat.getEstimationFlags();
    ds << static_cast<qint32>(flags.size());
    for (const auto& [propKey, flagVal] : flags) {
      ds << static_cast<int>(propKey) << static_cast<quint8>(flagVal ? 1 : 0);
    }
  }

  const auto& cellMatMap = materialData_->getAllCellAssignments();
  ds << static_cast<qint32>(cellMatMap.size());
  for (const auto& [cellId, matId] : cellMatMap) {
    ds << static_cast<qint64>(cellId) << matId;
  }

  // ---- 3. Boundary Conditions ----
  const auto& bcs = bcData_->getAllBCs();
  ds << static_cast<qint32>(bcs.size());
  for (const auto& bc : bcs) {
    ds << bc.getId();
    ds << QString::fromStdString(bc.getName());
    ds << static_cast<int>(bc.getType());
    unsigned char r, g, b;
    bc.getColor(r, g, b);
    ds << r << g << b;

    const auto& flowBC = bc.getFlowBC();
    ds << static_cast<quint8>(flowBC.active ? 1 : 0) << static_cast<qint32>(flowBC.values.size());
    for (const auto& [t, v] : flowBC.values)
      ds << t << v;

    const auto& transBC = bc.getTransportBC();
    ds << static_cast<quint8>(transBC.active ? 1 : 0) << static_cast<qint32>(transBC.values.size());
    for (const auto& [t, v] : transBC.values)
      ds << t << v;
  }

  // ---- 4. Time Step Data ----
  ds << timeStepData_->initialTimeStep()
      << timeStepData_->maximumTimeStep()
      << timeStepData_->timeStepMultiplier()
      << timeStepData_->totalSimulationTime();
  ds << timeStepData_->reductionFactor();
  const auto& outputTimes = timeStepData_->outputTimes();
  ds << static_cast<qint32>(outputTimes.size());
  for (double t : outputTimes)
    ds << t;

  // ---- 5. Wells ----
  const auto& wells = wellData_->getAllWells();
  ds << static_cast<qint32>(wells.size());
  for (const auto& well : wells) {
    ds << well.id();
    ds << QString::fromStdString(well.name());
    ds << well.x() << well.y() << well.z();
  }

  // ---- 6. Stresses ----
  ds << stressData_->getCurrentStressId();
  const auto& stresses = stressData_->getAllStresses();
  ds << static_cast<qint32>(stresses.size());
  for (const auto& stress : stresses) {
    ds << stress.id;
    ds << QString::fromStdString(stress.name);
    ds << static_cast<quint8>(stress.active ? 1 : 0);

    ds << static_cast<qint32>(stress.nodeBCAssignments.size());
    for (const auto& [nodeId, bcId] : stress.nodeBCAssignments) {
      ds << static_cast<qint64>(nodeId) << bcId;
    }

    ds << static_cast<qint32>(stress.wellAssignments.size());
    for (const auto& [wellId, wa] : stress.wellAssignments) {
      ds << wellId;
      ds << static_cast<quint8>(wa.isActive() ? 1 : 0);
      ds << static_cast<quint8>(wa.isMonitoring() ? 1 : 0);
      writeTimeValues(ds, wa.pumpingRates());
      writeTimeValues(ds, wa.injectionConcentrations());
      writeTimeValues(ds, wa.measuredHeads());
      writeTimeValues(ds, wa.measuredFluxX());
      writeTimeValues(ds, wa.measuredFluxY());
      writeTimeValues(ds, wa.measuredFluxZ());
      writeTimeValues(ds, wa.measuredMoisture());
      writeTimeValues(ds, wa.measuredConcentrations());
      writeTimeValues(ds, wa.measuredConcentrationFlux());
    }
  }

  // ---- 7. Model Settings ----
  const auto& s = modelSettings_;
  ds << s.title();
  ds << static_cast<int>(s.simulationType());
  ds << static_cast<int>(s.modelType());
  ds << static_cast<quint8>(s.isPicard() ? 1 : 0);
  ds << s.storageScheme();
  ds << static_cast<quint8>(s.isConstantConductivity() ? 1 : 0);
  ds << s.maxIterations();
  ds << s.headTolerance();
  ds << s.timeStepInitial() << s.timeStepMaximum() << s.timeStepMultiplier() << s.totalTime();
  ds << s.maxTimeStepReductions();
  ds << static_cast<quint8>(s.isPressureHead() ? 1 : 0);
  ds << static_cast<quint8>(s.tracePulse() ? 1 : 0);
  ds << s.partitioning() << s.forwardRate() << s.backwardRate() << s.equilibrium() << s.decay();
  ds << s.outputDirectory();
  ds << static_cast<quint8>(s.saveVTK() ? 1 : 0);
  ds << static_cast<quint8>(s.saveTecplot() ? 1 : 0);
  ds << s.outputInterval();

  // ---- 8. Initial conditions (optional; omitted when default) ----
  // Override ids use refined node numbering and must be valid for the saved grid.
  const auto ic = initialConditionData_.serialize();
  const Model::InitialConditionData::SerializedData defaults = Model::InitialConditionData().serialize();
  const long nodeCount = initialConditionNodeCount();
  std::map<long, Model::State> overrides; // sorted: the file does not depend on hash order
  for (const auto& [nodeId, state] : ic.nodeOverrides) {
    if (!Model::InitialConditionData::isValidEntry(nodeId, state, nodeCount)) {
      ds.setStatus(QDataStream::WriteFailed);
      return;
    }
    overrides.emplace(nodeId, state);
  }
  if (!Model::InitialConditionData::isValidUniform(ic.uniformHead, ic.uniformConcentration)) {
    ds.setStatus(QDataStream::WriteFailed);
    return;
  }
  const std::vector<unsigned char> refinement[3]{gridData_->xRefinement(), gridData_->yRefinement(),
                                                  gridData_->zRefinement()};
  const BaseCellMap baseCellId(refinement);
  const bool inverse = modelSettings_.modelType() == Model::ModelSettings::ModelType::Inverse;
  auto visitCellOverrides = [&](const auto& visit) {
    const Model::HydroPropertySet defaults;
    for (int cell = 0; cell < gridData_->cellPropertyCount(); ++cell) {
      auto baseline = defaults;
      const int materialId = materialData_->getCellMaterialId(cell);
      refreshAssignedCellProperties(baseline, *materialData_, static_cast<int>(baseCellId(cell)), materialId, inverse);
      const auto& actual = gridData_->cellProperties()[cell];
      const auto manual = gridData_->cellPropertyMask(cell);
      for (int index = 0; index < Model::HYDRO_PROPERTY_COUNT; ++index) {
        if (manual[index] || !sameProperty(actual.properties[index], baseline.properties[index])) {
          visit(cell, index, actual.properties[index]);
        }
      }
    }
  };
  qint64 cellPropertyCount = 0;
  visitCellOverrides([&](int, int, const Model::RandomValue&) { ++cellPropertyCount; });
  if (cellPropertyCount > std::numeric_limits<qint32>::max()) {
    ds.setStatus(QDataStream::WriteFailed);
    return;
  }
  const auto randomFields = materialData_->cachedRandomFields();
  const bool saveRandomFields = !randomFields.empty() ||
      std::any_of(materials.begin(), materials.end(), [](const auto& material) {
        return !material.isHomogeneous() && !material.getRandomProperties().empty();
      });
  const qint64 baseCells = gridData_->isInitialized()
      ? static_cast<qint64>(gridData_->nx()) * gridData_->ny() * gridData_->nz() : 0;
  for (const auto& field : randomFields) {
    if (static_cast<qint64>(field.values.size()) != baseCells ||
        !std::all_of(field.values.begin(), field.values.end(), [](double value) { return std::isfinite(value); })) {
      ds.setStatus(QDataStream::WriteFailed);
      return;
    }
  }
  if (ic.uniformHead != defaults.uniformHead || ic.uniformConcentration != defaults.uniformConcentration ||
      !overrides.empty() || cellPropertyCount > 0 || saveRandomFields || !hardData_->isEmpty()) {
    ds << kInitialConditionTag << ic.uniformHead << ic.uniformConcentration << static_cast<qint32>(overrides.size());
    for (const auto& [nodeId, state] : overrides) {
      ds << static_cast<qint64>(nodeId);
      writeState(ds, state);
    }
  }
  if (saveRandomFields) {
    ds << kRandomFieldsTag << static_cast<qint32>(randomFields.size());
    for (const auto& field : randomFields) {
      ds << static_cast<qint32>(field.materialId) << static_cast<qint32>(field.property)
         << static_cast<qint32>(field.values.size());
      for (const double value : field.values) ds << value;
    }
  }
  if (cellPropertyCount > 0) {
    ds << kCellPropertiesTag << static_cast<qint32>(cellPropertyCount);
    visitCellOverrides([&](const int cell, const int index, const Model::RandomValue& value) {
      ds << static_cast<qint32>(cell) << static_cast<quint8>(index) << static_cast<quint8>(value.isRandom)
         << value.mean << value.variance << static_cast<quint32>(value.seed)
         << static_cast<quint8>(value.covarianceType)
         << value.correlationScaleX << value.correlationScaleY << value.correlationScaleZ
         << static_cast<qint32>(value.property ? static_cast<int>(*value.property) : -1);
    });
  }
  if (!hardData_->isEmpty()) {
    for (const auto& point : hardData_->getAllDataPoints()) {
      if (!point.isValid()) {
        ds.setStatus(QDataStream::WriteFailed);
        return;
      }
      for (const auto property : kHardDataProperties) {
        if ((point.*property) && !std::isfinite(*(point.*property))) {
          ds.setStatus(QDataStream::WriteFailed);
          return;
        }
      }
    }
    ds << kHardDataTag << static_cast<qint32>(hardData_->count());
    for (const auto& point : hardData_->getAllDataPoints()) {
      ds << point.x << point.y << point.z;
      quint32 mask = 0;
      for (int index = 0; index < kHardDataPropertyCount; ++index)
        if ((point.*kHardDataProperties[index]).has_value()) mask |= quint32(1) << index;
      ds << mask;
      for (const auto property : kHardDataProperties)
        if (point.*property) ds << *(point.*property);
    }
  }
}

bool ProjectManager::readFromStream(QDataStream& ds) {
  if (!ds.device() || ds.device()->isSequential()) return false;
  std::unique_ptr<ProjectManager> scratch;
  try {
    scratch.reset(new ProjectManager);
    if (!scratch->readBody(ds) || ds.status() != QDataStream::Ok) {
      return false;
    }
    if (failLiveLoadForTest_) throw std::bad_alloc();
  } catch (const std::exception&) {
    return false;
  }
  const bool wasClean = undoStack_->isClean();
  const bool wasHoldingDirtySignal = holdDirtySignal_;
  holdDirtySignal_ = true;
  replacingData_ = true;
  gridData_->swapData(*scratch->gridData_);
  materialData_->swapData(*scratch->materialData_);
  bcData_->swapData(*scratch->bcData_);
  wellData_->swapData(*scratch->wellData_);
  stressData_->swapData(*scratch->stressData_);
  hardData_->swapData(*scratch->hardData_);
  initialConditionData_.swapData(scratch->initialConditionData_);
  std::swap(*timeStepData_, *scratch->timeStepData_);
  std::swap(modelSettings_, scratch->modelSettings_);
  {
    const QSignalBlocker blocker(undoStack_.get());
    undoStack_->clear();
  }
  scratch.reset();
  nonUndoableDirty_ = false;
  replacingData_ = false;
  const auto notify = [](const auto& callback) {
    try {
      callback();
    } catch (...) {
      qWarning("Project loaded, but a notification handler failed");
    }
  };
  notify([&] { emit undoStack_->indexChanged(undoStack_->index()); });
  notify([&] { emit undoStack_->canUndoChanged(undoStack_->canUndo()); });
  notify([&] { emit undoStack_->undoTextChanged(undoStack_->undoText()); });
  notify([&] { emit undoStack_->canRedoChanged(undoStack_->canRedo()); });
  notify([&] { emit undoStack_->redoTextChanged(undoStack_->redoText()); });
  if (wasClean != undoStack_->isClean()) {
    notify([&] { emit undoStack_->cleanChanged(undoStack_->isClean()); });
  }
  notify([&] { emit materialData_->materialsChanged(); });
  notify([&] { emit bcData_->bcsChanged(); });
  notify([&] { emit stressData_->stressesChanged(); });
  notify([&] { emit stressData_->currentStressChanged(stressData_->getCurrentStressId()); });
  ignoreNextHardDataNotification_ = true;
  notify([&] { emit hardData_->hardDataChanged(); });
  ignoreNextHardDataNotification_ = false;
  ignoreNextInitialConditionNotification_ = true;
  notify([&] { emit initialConditionData_.initialConditionsChanged(); });
  ignoreNextInitialConditionNotification_ = false;
  holdDirtySignal_ = wasHoldingDirtySignal;
  notify([&] { emitIfDirtyChanged(); });
  return true;
}

bool ProjectManager::readBody(QDataStream& ds) {
  // ---- 1. Grid ----
  quint8 hasGrid = 0;
  ds >> hasGrid;
  if (ds.status() != QDataStream::Ok) return false;
  qint64 savedNodes = 0; // nodes of the grid as saved (refined numbering), for validating initial-condition ids

  if (hasGrid) {
    qint32 nx, ny, nz;
    double originX, originY, originZ;
    ds >> nx >> ny >> nz >> originX >> originY >> originZ;
    if (ds.status() != QDataStream::Ok || !gridWithinSizeLimit(nx, ny, nz, false)) return false;

    qint32 xsSize;
    ds >> xsSize;
    if (ds.status() != QDataStream::Ok || xsSize != nx) return false;
    std::vector<double> xs(xsSize);
    for (double& v : xs)
      ds >> v;

    qint32 ysSize;
    ds >> ysSize;
    if (ds.status() != QDataStream::Ok || ysSize != ny) return false;
    std::vector<double> ys(ysSize);
    for (double& v : ys)
      ds >> v;

    qint32 zsSize;
    ds >> zsSize;
    if (ds.status() != QDataStream::Ok || zsSize != nz) return false;
    std::vector<double> zs(zsSize);
    for (double& v : zs)
      ds >> v;

    qint32 xrSize;
    ds >> xrSize;
    if (ds.status() != QDataStream::Ok || xrSize < 0 || xrSize > nx) return false;
    std::vector<unsigned char> xr(xrSize);
    for (auto& b : xr)
      ds >> b;

    qint32 yrSize;
    ds >> yrSize;
    if (ds.status() != QDataStream::Ok || yrSize < 0 || yrSize > ny) return false;
    std::vector<unsigned char> yr(yrSize);
    for (auto& b : yr)
      ds >> b;

    qint32 zrSize;
    ds >> zrSize;
    if (ds.status() != QDataStream::Ok || zrSize < 0 || zrSize > nz) return false;
    std::vector<unsigned char> zr(zrSize);
    for (auto& b : zr)
      ds >> b;

    if (ds.status() != QDataStream::Ok)
      return false;
    const qint64 refinedNx = refinedCells(nx, xr);
    const qint64 refinedNy = refinedCells(ny, yr);
    const qint64 refinedNz = refinedCells(nz, zr);
    // Cell counts and point ids are stored as int, including in GridBuilder's index arithmetic.
    constexpr qint64 maxLoadedCells = std::numeric_limits<int>::max();
    if (refinedNx <= 0 || refinedNy <= 0 || refinedNz <= 0 ||
        refinedNx > maxLoadedCells / refinedNy || refinedNx * refinedNy > maxLoadedCells / refinedNz) return false;
    if (refinedNx + 1 > maxLoadedCells / (refinedNy + 1) ||
        (refinedNx + 1) * (refinedNy + 1) > maxLoadedCells / (refinedNz + 1)) return false;
    savedNodes = (refinedNx + 1) * (refinedNy + 1) * (refinedNz + 1);
    const quint64 availableMemory = availableLoadMemory();
    const quint64 estimatedBytes =
        quint64(refinedNx * refinedNy * refinedNz) * (sizeof(Model::HydroPropertySet) + 128) +
        quint64(savedNodes) * 32 + quint64(nx) * quint64(ny) * quint64(nz) * sizeof(Model::HydroPropertySet);
    if (availableMemory != 0 && estimatedBytes > availableMemory - availableMemory / 4) return false;

    // Build grid in place: views hold connections to this object (see newProject)
    gridData_->clear();
    gridData_->initialize(nx, ny, nz, xs, ys, zs);
    gridData_->setOrigin(originX, originY, originZ);
    for (int i = 0; i < static_cast<int>(xr.size()); ++i)
      gridData_->refineCellsInDirection('X', i, i, xr[i]);
    for (int i = 0; i < static_cast<int>(yr.size()); ++i)
      gridData_->refineCellsInDirection('Y', i, i, yr[i]);
    for (int i = 0; i < static_cast<int>(zr.size()); ++i)
      gridData_->refineCellsInDirection('Z', i, i, zr[i]);
    if (!rebuildGrid()) return false;
    gridData_->resizeCellProperties(gridData_->getTotalCellsWithRefinement());

    qint32 numCellMats;
    ds >> numCellMats;
    if (!countFits(ds, numCellMats, 4)) return false;
    for (qint32 i = 0; i < numCellMats; ++i) {
      qint32 matId;
      ds >> matId;
      gridData_->setCellMaterial(i, matId);
    }
  } else {
    gridData_->clear();
  }

  // ---- 2. Materials ----
  materialData_->clearMaterials();
  materialData_->clearCellAssignments();

  qint32 numMaterials;
  ds >> numMaterials;
  if (!countFits(ds, numMaterials, 37)) return false; // smallest record: fixed fields plus empty name
  for (qint32 i = 0; i < numMaterials; ++i) {
    qint32 id;
    ds >> id;
    QString name;
    ds >> name;
    qint32 r, g, b, a;
    ds >> r >> g >> b >> a;
    quint8 isHomo;
    ds >> isHomo;
    qint32 constitModel;
    ds >> constitModel;

    MaterialDefinition mat(id, name.toStdString());
    mat.setColor(QColor(r, g, b, a));
    mat.setHomogeneous(isHomo != 0);
    mat.setConstitutiveModel(static_cast<Model::ConstitutiveModel>(constitModel));

    qint32 numProps;
    ds >> numProps;
    if (!countFits(ds, numProps, 13)) return false;
    for (qint32 j = 0; j < numProps; ++j) {
      qint32 propKey;
      ds >> propKey;
      quint8 isRandom;
      ds >> isRandom;
      double mean;
      ds >> mean;
      if (isRandom) {
        double variance;
        quint32 seed;
        qint32 covType;
        double corrX, corrY, corrZ;
        ds >> variance >> seed >> covType >> corrX >> corrY >> corrZ;
        Model::RandomValue rv(mean, variance, seed,
                              static_cast<Model::CovarianceType>(covType),
                              corrX, corrY, corrZ);
        mat.setProperty(static_cast<Model::HydroProperty>(propKey), rv);
      } else {
        mat.setProperty(static_cast<Model::HydroProperty>(propKey), mean);
      }
    }

    qint32 numFlags;
    ds >> numFlags;
    if (!countFits(ds, numFlags, 5)) return false;
    for (qint32 j = 0; j < numFlags; ++j) {
      qint32 propKey;
      quint8 flagVal;
      ds >> propKey >> flagVal;
      mat.setPropertyEstimation(static_cast<Model::HydroProperty>(propKey), flagVal != 0);
    }

    materialData_->directAddMaterial(mat);
  }

  qint32 numCellAssign;
  ds >> numCellAssign;
  if (!countFits(ds, numCellAssign, 12)) return false;
  for (qint32 i = 0; i < numCellAssign; ++i) {
    qint64 cellId;
    qint32 matId;
    ds >> cellId >> matId;
    if (ds.status() != QDataStream::Ok) return false;
    materialData_->assignMaterialToCell(static_cast<long>(cellId), matId);
  }

  // ---- 3. Boundary Conditions ----
  bcData_->clearBCs();

  qint32 numBCs;
  ds >> numBCs;
  if (!countFits(ds, numBCs, 25)) return false;
  for (qint32 i = 0; i < numBCs; ++i) {
    qint32 id;
    ds >> id;
    QString name;
    ds >> name;
    qint32 type;
    ds >> type;
    unsigned char cr, cg, cb;
    ds >> cr >> cg >> cb;

    BoundaryCondition bc(name.toStdString(), static_cast<Model::BCType>(type));
    bc.setId(id);
    bc.setColor(cr, cg, cb);

    quint8 flowActive;
    qint32 flowCount;
    ds >> flowActive >> flowCount;
    bc.getFlowBC().active = flowActive != 0;
    bc.getFlowBC().values.clear();
    if (!countFits(ds, flowCount, 16)) return false;
    for (qint32 j = 0; j < flowCount; ++j) {
      double t, v;
      ds >> t >> v;
      if (ds.status() != QDataStream::Ok) return false;
      bc.getFlowBC().values[t] = v;
    }

    quint8 transActive;
    qint32 transCount;
    ds >> transActive >> transCount;
    bc.getTransportBC().active = transActive != 0;
    bc.getTransportBC().values.clear();
    if (!countFits(ds, transCount, 16)) return false;
    for (qint32 j = 0; j < transCount; ++j) {
      double t, v;
      ds >> t >> v;
      if (ds.status() != QDataStream::Ok) return false;
      bc.getTransportBC().values[t] = v;
    }

    bcData_->directAddBC(bc);
  }

  // ---- 4. Time Step Data ----
  {
    double idt, maxdt, mult, total;
    qint32 redFactor;
    ds >> idt >> maxdt >> mult >> total >> redFactor;
    timeStepData_->setInitialTimeStep(idt);
    timeStepData_->setMaximumTimeStep(maxdt);
    timeStepData_->setTimeStepMultiplier(mult);
    timeStepData_->setTotalSimulationTime(total);
    timeStepData_->setReductionFactor(redFactor);
    timeStepData_->clearOutputTimes();
    qint32 numOutputTimes;
    ds >> numOutputTimes;
    if (!countFits(ds, numOutputTimes, 8)) return false;
    for (qint32 i = 0; i < numOutputTimes; ++i) {
      double t;
      ds >> t;
      timeStepData_->addOutputTime(t);
    }
  }

  // ---- 5. Wells ----
  {
    // In place and silent, as in newProject: the load is not an edit, and the GUI refreshes the wells after it
    const QSignalBlocker wellBlock(wellData_.get());
    wellData_->clear();
  }

  qint32 numWells;
  ds >> numWells;
  if (!countFits(ds, numWells, 32)) return false;
  for (qint32 i = 0; i < numWells; ++i) {
    qint32 id;
    ds >> id;
    QString name;
    ds >> name;
    double x, y, z;
    ds >> x >> y >> z;

    Model::WellDefinition well;
    well.setId(id);
    well.setName(name.toStdString());
    well.setX(x);
    well.setY(y);
    well.setZ(z);
    wellData_->directAddWell(well);
  }

  // ---- 6. Stresses ----
  stressData_->clearAll();

  qint32 savedCurrentStressId;
  ds >> savedCurrentStressId;
  qint32 numStresses;
  ds >> numStresses;
  if (!countFits(ds, numStresses, 17)) return false;
  for (qint32 i = 0; i < numStresses; ++i) {
    qint32 id;
    ds >> id;
    QString name;
    ds >> name;
    quint8 active;
    ds >> active;

    Model::Stress stress;
    stress.id = id;
    stress.name = name.toStdString();
    stress.active = active != 0;

    qint32 numBCAssign;
    ds >> numBCAssign;
    if (!countFits(ds, numBCAssign, 12)) return false;
    for (qint32 j = 0; j < numBCAssign; ++j) {
      qint64 nodeId;
      qint32 bcId;
      ds >> nodeId >> bcId;
      // Same id rule as the initial-condition overrides: a node of the grid as saved
      if (ds.status() != QDataStream::Ok || nodeId < 0 || nodeId >= savedNodes) return false;
      stress.nodeBCAssignments[static_cast<long>(nodeId)] = bcId;
    }

    qint32 numWellAssign;
    ds >> numWellAssign;
    if (!countFits(ds, numWellAssign, 30)) return false;
    for (qint32 j = 0; j < numWellAssign; ++j) {
      qint32 wellId;
      ds >> wellId;
      quint8 isActive, isMonitoring;
      ds >> isActive >> isMonitoring;

      Model::WellStressAssignment wa;
      wa.setWellId(wellId);
      wa.setActive(isActive != 0);
      wa.setMonitoring(isMonitoring != 0);

      std::vector<Model::TimeValue> series;
      if (!readTimeValues(ds, series)) return false;
      wa.setPumpingRates(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setInjectionConcentrations(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredHeads(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredFluxX(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredFluxY(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredFluxZ(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredMoisture(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredConcentrations(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredConcentrationFlux(series);

      stress.wellAssignments[wellId] = wa;
    }

    stressData_->directAddStress(stress);
  }

  if (ds.status() != QDataStream::Ok)
    return false;

  // Restore current stress selection
  stressData_->setCurrentStress(savedCurrentStressId);

  // ---- 7. Model Settings ----
  // Always present (kProjectVersion 2 writes them): a body that ends here was cut, e.g. by a damaged
  // view offset, and must not load as "no settings" (it would keep the open project's settings).
  {
    QString title;
    ds >> title;
    qint32 simType, modType;
    ds >> simType >> modType;
    quint8 isPicard;
    ds >> isPicard;
    qint32 storScheme;
    ds >> storScheme;
    quint8 isConstCond;
    ds >> isConstCond;
    qint32 maxIter;
    ds >> maxIter;
    double headTol;
    ds >> headTol;
    double tsInit, tsMax, tsMult, tsTotal;
    ds >> tsInit >> tsMax >> tsMult >> tsTotal;
    qint32 maxTsRed;
    ds >> maxTsRed;
    quint8 pressHead, tracePulse;
    ds >> pressHead >> tracePulse;
    double partitioning, fwdRate, bwdRate, equil, decay;
    ds >> partitioning >> fwdRate >> bwdRate >> equil >> decay;
    QString outDir;
    ds >> outDir;
    quint8 saveVTK, saveTec;
    ds >> saveVTK >> saveTec;
    qint32 outInterval;
    ds >> outInterval;

    modelSettings_.setTitle(title);
    modelSettings_.setSimulationType(static_cast<Model::ModelSettings::SimulationType>(simType));
    modelSettings_.setModelType(static_cast<Model::ModelSettings::ModelType>(modType));
    modelSettings_.setIsPicard(isPicard != 0);
    modelSettings_.setStorageScheme(storScheme);
    modelSettings_.setIsConstantConductivity(isConstCond != 0);
    modelSettings_.setMaxIterations(maxIter);
    modelSettings_.setHeadTolerance(headTol);
    modelSettings_.setTimeStepInitial(tsInit);
    modelSettings_.setTimeStepMaximum(tsMax);
    modelSettings_.setTimeStepMultiplier(tsMult);
    modelSettings_.setTotalTime(tsTotal);
    modelSettings_.setMaxTimeStepReductions(maxTsRed);
    modelSettings_.setIsPressureHead(pressHead != 0);
    modelSettings_.setTracePulse(tracePulse != 0);
    modelSettings_.setPartitioning(partitioning);
    modelSettings_.setForwardRate(fwdRate);
    modelSettings_.setBackwardRate(bwdRate);
    modelSettings_.setEquilibrium(equil);
    modelSettings_.setDecay(decay);
    modelSettings_.setOutputDirectory(outDir);
    modelSettings_.setSaveVTK(saveVTK != 0);
    modelSettings_.setSaveTecplot(saveTec != 0);
    modelSettings_.setOutputInterval(outInterval);
  }

  if (ds.status() != QDataStream::Ok) {
    return false; // the settings block has no check of its own
  }

  // ---- 8. Initial conditions ----
  // A body that ends after the settings is an older file: default initial conditions. Anything else must be a
  // whole, valid block; a cut or damaged one fails the load (the scratch parse keeps the open project intact).
  Model::InitialConditionData::SerializedData ic = Model::InitialConditionData().serialize();
  if (!ds.atEnd()) {
    quint32 tag;
    qint32 count;
    ds >> tag >> ic.uniformHead >> ic.uniformConcentration >> count;
    // Smallest entry: node id (8) + field mask (1).
    if (ds.status() != QDataStream::Ok || tag != kInitialConditionTag || count < 0 ||
        count > ds.device()->bytesAvailable() / 9 ||
        !Model::InitialConditionData::isValidUniform(ic.uniformHead, ic.uniformConcentration)) {
      return false;
    }
    for (qint32 i = 0; i < count; ++i) {
      qint64 nodeId;
      ds >> nodeId;
      Model::State state;
      // Validate before inserting, and refuse a repeated id, so a later entry cannot overwrite an earlier one.
      if (ds.status() != QDataStream::Ok || !readState(ds, state) || nodeId < 0 || nodeId >= savedNodes ||
          !Model::InitialConditionData::isValidEntry(static_cast<long>(nodeId), state, static_cast<long>(savedNodes)) ||
          !ic.nodeOverrides.emplace(static_cast<long>(nodeId), state).second) {
        return false;
      }
    }
  }
  initialConditionData_.deserialize(ic);
  if (!initialConditionData_.isValid()) return false;
  bool hasRandomFields = false;
  if (!ds.atEnd()) {
    const qint64 sectionPosition = ds.device()->pos();
    quint32 tag;
    ds >> tag;
    if (ds.status() != QDataStream::Ok || !ds.device()->seek(sectionPosition)) return false;
    if (tag == kRandomFieldsTag) {
      qint32 count;
      ds >> tag >> count;
      const qint64 baseCells = gridData_->isInitialized()
          ? static_cast<qint64>(gridData_->nx()) * gridData_->ny() * gridData_->nz() : 0;
      if (ds.status() != QDataStream::Ok || count < 0 ||
          count > ds.device()->bytesAvailable() / 12 ||
          count > static_cast<qint64>(materialData_->getAllMaterials().size()) * Model::HYDRO_PROPERTY_COUNT)
        return false;
      std::vector<Model::MaterialData::CachedRandomField> fields;
      fields.reserve(count);
      for (int entry = 0; entry < count; ++entry) {
        qint32 materialId, property, size;
        ds >> materialId >> property >> size;
        if (ds.status() != QDataStream::Ok || size != baseCells ||
            size < 0 || size > ds.device()->bytesAvailable() / 8 ||
            property < 0 || property >= Model::HYDRO_PROPERTY_COUNT) return false;
        Model::MaterialData::CachedRandomField field{materialId, static_cast<Model::HydroProperty>(property), {}};
        field.values.resize(size);
        for (double& value : field.values) ds >> value;
        if (ds.status() != QDataStream::Ok) return false;
        fields.push_back(std::move(field));
      }
      if (!materialData_->setCachedRandomFields(fields)) return false;
      hasRandomFields = true;
    }
  }
  if (!hasRandomFields && gridData_->isInitialized()) {
    const auto& xSpacing = gridData_->xSpacing();
    const auto& ySpacing = gridData_->ySpacing();
    const auto& zSpacing = gridData_->zSpacing();
    for (const auto& material : materialData_->getAllMaterials()) {
      if (material.isHomogeneous()) continue;
      for (int index = 0; index < Model::HYDRO_PROPERTY_COUNT; ++index) {
        const auto property = static_cast<Model::HydroProperty>(index);
        const auto& value = material.getProperty(property);
        if (value.isRandom && value.variance > 0.0 && !material.isPropertyEstimated(property) &&
            !materialData_->generateRandomFieldForSingleProperty(
                material.id(), property, gridData_->nx(), gridData_->ny(), gridData_->nz(),
                xSpacing[0], ySpacing[0], zSpacing[0])) return false;
      }
    }
  }
  // Restore material-derived values before applying saved per-cell overrides.
  updateCellPropertiesFromMaterials();
  if (!ds.atEnd()) {
    const qint64 sectionPosition = ds.device()->pos();
    quint32 nextTag;
    ds >> nextTag;
    if (ds.status() != QDataStream::Ok || !ds.device()->seek(sectionPosition)) return false;
    if (nextTag == kCellPropertiesTag) {
      quint32 tag;
      qint32 count;
      ds >> tag >> count;
      constexpr qint64 recordBytes = 55;
      if (ds.status() != QDataStream::Ok || tag != kCellPropertiesTag || count <= 0 ||
          count > ds.device()->bytesAvailable() / recordBytes ||
          static_cast<qint64>(count) > static_cast<qint64>(gridData_->cellPropertyCount()) * Model::HYDRO_PROPERTY_COUNT) {
        return false;
      }
      std::pair<int, int> previous{-1, -1};
      for (int entry = 0; entry < count; ++entry) {
        qint32 cell, property;
        quint8 index, random, covariance;
        quint32 seed;
        Model::RandomValue value;
        ds >> cell >> index >> random >> value.mean >> value.variance >> seed >> covariance
           >> value.correlationScaleX >> value.correlationScaleY >> value.correlationScaleZ >> property;
        if (ds.status() != QDataStream::Ok || cell < 0 || cell >= gridData_->cellPropertyCount() ||
            index >= Model::HYDRO_PROPERTY_COUNT || random > 1 || covariance > 2 || property < -1 ||
            property >= Model::HYDRO_PROPERTY_COUNT || std::pair<int, int>{cell, index} <= previous) return false;
        previous = {cell, index};
        value.isRandom = random != 0;
        value.seed = seed;
        value.covarianceType = static_cast<Model::CovarianceType>(covariance);
        if (property >= 0) value.property = static_cast<Model::HydroProperty>(property);
        auto properties = gridData_->getCellProperties(cell);
        properties.properties[index] = value;
        gridData_->setCellProperties(cell, properties);
        auto mask = gridData_->cellPropertyMask(cell);
        mask.set(index);
        gridData_->setCellPropertyMask(cell, mask);
      }
    }
  }
  if (!ds.atEnd()) {
    quint32 tag;
    qint32 count;
    ds >> tag >> count;
    if (ds.status() != QDataStream::Ok || tag != kHardDataTag || count < 0 ||
        count > ds.device()->bytesAvailable() / 28) return false;
    for (int entry = 0; entry < count; ++entry) {
      Model::HardDataPoint point;
      quint32 mask;
      ds >> point.x >> point.y >> point.z >> mask;
      if (ds.status() != QDataStream::Ok || (mask >> kHardDataPropertyCount) != 0) return false;
      for (int index = 0; index < kHardDataPropertyCount; ++index) {
        if (mask & (quint32(1) << index)) {
          double value;
          ds >> value;
          if (ds.status() != QDataStream::Ok || !std::isfinite(value)) return false;
          point.*kHardDataProperties[index] = value;
        }
      }
      if (!point.isValid()) return false;
      hardData_->addDataPoint(point);
    }
    if (!ds.atEnd()) return false;
  }
  return true;
}

} // namespace Module

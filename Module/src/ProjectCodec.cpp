#include "ProjectCodec.h"
#include "ProjectManager.h"
#include "AxisCoordinates.h"
#include "ProjectSection.h"
#include "ProjectSections.h"
#include "BaseCellMap.h"
#include "CellProvenance.h"
#include "GridBuilder.h"
#include "GridCounts.h"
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
#include <array>
#include <limits>
#include <new>
#include <optional>
#include <set>
#include <unordered_map>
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


std::string wellSeriesError(const Model::WellDefinition* well, int wellId, const Model::Stress& stress,
                            const std::string& problem) {
  return "Well '" + (well ? well->name() : std::to_string(wellId)) + "' in stress '" + stress.name + "': " + problem;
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

} // namespace


ProjectContents::ProjectContents()
    : gridData(std::make_unique<Model::GridData>()),
      materialData(std::make_unique<Model::MaterialData>()),
      bcData(std::make_unique<Model::BoundaryConditionData>()),
      timeStepData(std::make_unique<Model::TimeStepData>()),
      wellData(std::make_unique<Model::WellData>()),
      stressData(std::make_unique<Model::StressData>()),
      hardData(std::make_unique<Model::HardData>()) {
  materialData->initializeWithDefaultMaterial(0); // 0 cells until a grid exists
}

ProjectContents::~ProjectContents() = default;

bool rebuildGridMesh(Model::GridData& grid) {
  const auto x = Model::axisCoordinates(grid.originX(), grid.xSpacing(), grid.xRefinement());
  const auto y = Model::axisCoordinates(grid.originY(), grid.ySpacing(), grid.yRefinement());
  const auto z = Model::axisCoordinates(grid.originZ(), grid.zSpacing(), grid.zRefinement());
  if (!Model::axisRepresentable(x) || !Model::axisRepresentable(y) || !Model::axisRepresentable(z)) return false;
  auto mesh = GridBuilder::BuildHexGridFromCoordinates(x, y, z);
  if (!mesh) return false;
  grid.setGrid(mesh);
  return true;
}

void refreshCellProperties(Model::GridData& grid, const Model::MaterialData& materials,
                           const Model::ModelSettings& settings) {
  if (!grid.isInitialized()) return;
  // Every property slot (refined cells included), from MaterialData's assignments. A cell with no
  // material keeps its stored value: it has no definition to derive one from.
  const int slotCount = grid.cellPropertyCount();
  const auto base = CellBase::live(grid, materials, settings);
  for (int cellId = 0; cellId < slotCount; ++cellId) {
    if (const int materialId = materials.getCellMaterialId(cellId); materialId != 0) {
      const auto cell = base.resetToMaterial(cellId, materialId);
      grid.setCellProperties(cellId, cell.properties);
      grid.setCellPropertyMask(cellId, cell.mask);
    }
  }
}

// ---- Time step data (section 4) and model settings (section 7): each encode beside its decode ----

static void encodeTimeSteps(QDataStream& ds, const ProjectManager& pm) {
  const auto& steps = pm.timeStepData();
  ds << steps.initialTimeStep() << steps.maximumTimeStep() << steps.timeStepMultiplier()
     << steps.totalSimulationTime();
  ds << steps.reductionFactor();
  const auto& outputTimes = steps.outputTimes();
  ds << static_cast<qint32>(outputTimes.size());
  for (double t : outputTimes)
    ds << t;
}

static bool decodeTimeSteps(QDataStream& ds, ProjectContents& c) {
  double idt, maxdt, mult, total;
  qint32 redFactor;
  ds >> idt >> maxdt >> mult >> total >> redFactor;
  c.timeStepData->setInitialTimeStep(idt);
  c.timeStepData->setMaximumTimeStep(maxdt);
  c.timeStepData->setTimeStepMultiplier(mult);
  c.timeStepData->setTotalSimulationTime(total);
  c.timeStepData->setReductionFactor(redFactor);
  c.timeStepData->clearOutputTimes();
  qint32 numOutputTimes;
  ds >> numOutputTimes;
  if (!countFits(ds, numOutputTimes, 8)) return false;
  for (qint32 i = 0; i < numOutputTimes; ++i) {
    double t;
    ds >> t;
    c.timeStepData->addOutputTime(t);
  }
  return true; // a project with bad steps still opens: the Settings panel says why and Run refuses
}

static void encodeSettings(QDataStream& ds, const ProjectManager& pm) {
  const auto& s = pm.modelSettings();
  ds << s.title();
  ds << static_cast<int>(s.simulationType());
  ds << static_cast<int>(s.modelType());
  ds << static_cast<quint8>(s.isPicard() ? 1 : 0);
  ds << s.storageScheme();
  ds << static_cast<quint8>(s.isConstantConductivity() ? 1 : 0);
  ds << s.maxIterations();
  ds << s.headTolerance();
  // Time stepping is owned by TimeStepData (section 4). These five slots keep their place in the
  // layout so existing files still parse; load reads them and drops them.
  const auto& steps = pm.timeStepData();
  ds << steps.initialTimeStep() << steps.maximumTimeStep() << steps.timeStepMultiplier()
     << steps.totalSimulationTime();
  ds << static_cast<qint32>(steps.reductionFactor());
  ds << static_cast<quint8>(s.isPressureHead() ? 1 : 0);
  ds << static_cast<quint8>(s.tracePulse() ? 1 : 0);
  ds << s.partitioning() << s.forwardRate() << s.backwardRate() << s.equilibrium() << s.decay();
  // Output directory, VTK and Tecplot flags and interval: nothing reads them. The slots stay for the format;
  // saved as the old defaults so older builds read the file as before.
  ds << QString() << static_cast<quint8>(1) << static_cast<quint8>(0) << static_cast<qint32>(10);
}

// Always present (kProjectVersion 2 writes them): a body that ends here was cut, e.g. by a damaged
// view offset, and must not load as "no settings" (it would keep the open project's settings).
static bool decodeSettings(QDataStream& ds, ProjectContents& c) {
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
  QString unusedOutputDirectory;
  quint8 unusedSaveVtk, unusedSaveTecplot;
  qint32 unusedOutputInterval;
  ds >> unusedOutputDirectory >> unusedSaveVtk >> unusedSaveTecplot >> unusedOutputInterval; // slots kept for the format
  if (ds.status() != QDataStream::Ok) return false; // the settings block has no check of its own

  c.modelSettings.setTitle(title);
  c.modelSettings.setSimulationType(static_cast<Model::ModelSettings::SimulationType>(simType));
  c.modelSettings.setModelType(static_cast<Model::ModelSettings::ModelType>(modType));
  c.modelSettings.setIsPicard(isPicard != 0);
  c.modelSettings.setStorageScheme(storScheme);
  c.modelSettings.setIsConstantConductivity(isConstCond != 0);
  c.modelSettings.setMaxIterations(maxIter == 1 ? 2 : maxIter); // old builds allowed 1 and exported 2; any other out-of-range value is refused below
  c.modelSettings.setHeadTolerance(headTol);
  c.modelSettings.setIsPressureHead(pressHead != 0);
  c.modelSettings.setTracePulse(tracePulse != 0);
  c.modelSettings.setPartitioning(partitioning);
  c.modelSettings.setForwardRate(fwdRate);
  c.modelSettings.setBackwardRate(bwdRate);
  c.modelSettings.setEquilibrium(equil);
  c.modelSettings.setDecay(decay);
  // Unlike time steps (one panel, which can show and repair a bad value), model settings are a hard load
  // error: the Settings and Inverse Control panels each write the whole ModelSettings, so a bad field
  // owned by one panel would make every write from the other refuse.
  if (!c.modelSettings.isValid()) return false;
  return true;
}

// Wells: id, name and position.
static void encodeWells(QDataStream& ds, const ProjectManager& pm) {
  const auto& wells = pm.wellData().getAllWells();
  ds << static_cast<qint32>(wells.size());
  for (const auto& well : wells) {
    ds << well.id();
    ds << QString::fromStdString(well.name());
    ds << well.x() << well.y() << well.z();
  }
}

// Stresses with their node and well assignments. False (with whyNot set, and the stream failed) when a well
// assignment's series breaks the rule: nothing that the load would refuse may be saved.
static bool encodeStresses(QDataStream& ds, const ProjectManager& pm, std::string* whyNot) {
  ds << pm.stressData().getCurrentStressId();
  const auto& stresses = pm.stressData().getAllStresses();
  ds << static_cast<qint32>(stresses.size());
  for (const auto& stress : stresses) {
    ds << stress.id;
    ds << QString::fromStdString(stress.name);
    ds << quint8(1); // Format slot kept for older readers, which treat 1 as an active stress

    ds << static_cast<qint32>(stress.nodeBCAssignments.size());
    for (const auto& [nodeId, bcId] : stress.nodeBCAssignments) {
      ds << static_cast<qint64>(nodeId) << bcId;
    }

    ds << static_cast<qint32>(stress.wellAssignments.size());
    for (const auto& [wellId, wa] : stress.wellAssignments) {
      // A backstop: updateStress refuses such an assignment and the load repairs one, so none should reach here.
      if (const auto problem = wa.seriesProblem(); !problem.empty()) {
        if (whyNot) *whyNot = wellSeriesError(pm.wellData().getWell(wellId), wellId, stress, problem);
        ds.setStatus(QDataStream::WriteFailed);
        return false;
      }
      ds << wellId;
      ds << static_cast<quint8>(wa.isActive() ? 1 : 0);
      ds << static_cast<quint8>(wa.isMonitoring() ? 1 : 0);
      for (const auto& s : Model::WellStressAssignment::series()) writeTimeValues(ds, s.read(wa));
    }
  }
  return true;
}

// Materials with their properties and estimation flags, then the cell assignments.
static void encodeMaterials(QDataStream& ds, const ProjectManager& pm) {
  const auto& materials = pm.materialData().getAllMaterials();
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

  const auto& cellMatMap = pm.materialData().getAllCellAssignments();
  ds << static_cast<qint32>(cellMatMap.size());
  for (const auto& [cellId, matId] : cellMatMap) {
    ds << static_cast<qint64>(cellId) << matId;
  }
}

// Boundary conditions with their flow and transport series.
static void encodeBCs(QDataStream& ds, const ProjectManager& pm) {
  const auto& bcs = pm.bcData().getAllBCs();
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
}

// Grid: size, origin, spacing and refinement, then the cell material slot kept for older readers.
static void encodeGrid(QDataStream& ds, const ProjectManager& pm) {
  quint8 hasGrid = pm.gridData().isInitialized() ? 1 : 0;
  ds << hasGrid;
  if (hasGrid) {
    ds << pm.gridData().nx()
        << pm.gridData().ny()
        << pm.gridData().nz();
    ds << pm.gridData().originX() << pm.gridData().originY() << pm.gridData().originZ();

    const auto& xs = pm.gridData().xSpacing();
    const auto& ys = pm.gridData().ySpacing();
    const auto& zs = pm.gridData().zSpacing();
    ds << static_cast<qint32>(xs.size());
    for (double v : xs)
      ds << v;
    ds << static_cast<qint32>(ys.size());
    for (double v : ys)
      ds << v;
    ds << static_cast<qint32>(zs.size());
    for (double v : zs)
      ds << v;

    const auto& xr = pm.gridData().xRefinement();
    const auto& yr = pm.gridData().yRefinement();
    const auto& zr = pm.gridData().zRefinement();
    ds << static_cast<qint32>(xr.size());
    for (unsigned char b : xr)
      ds << b;
    ds << static_cast<qint32>(yr.size());
    for (unsigned char b : yr)
      ds << b;
    ds << static_cast<qint32>(zr.size());
    for (unsigned char b : zr)
      ds << b;

    // Format slot kept for older readers; Material data owns the assignment, so write it from there.
    // One entry per base cell keeps the count within what earlier releases accept.
    ds << static_cast<qint32>(pm.gridData().totalCells());
    for (int i = 0; i < pm.gridData().totalCells(); ++i)
      ds << static_cast<qint32>(pm.materialData().getCellMaterialId(i));
  }
}

void encodeProject(QDataStream& ds, const ProjectManager& pm, std::string* whyNot) {
  if (whyNot) whyNot->clear();
  // ---- 1. Grid ----
  encodeGrid(ds, pm);

  // ---- 2. Materials ----
  encodeMaterials(ds, pm);

  // ---- 3. Boundary Conditions ----
  encodeBCs(ds, pm);

  // ---- 4. Time Step Data ----
  encodeTimeSteps(ds, pm);

  // ---- 5. Wells ----
  encodeWells(ds, pm);

  // ---- 6. Stresses ----
  if (!encodeStresses(ds, pm, whyNot)) return;

  // ---- 7. Model Settings ----
  encodeSettings(ds, pm);

  // ---- 8. Optional sections ----
  // Each is checked and encoded before anything is written, so a bad one leaves nothing half-written. The
  // initial-conditions section is the anchor: it is also written when any later section is.
  const std::array later{Sections::encodeRandomFields(ds, pm), Sections::encodeCellProperties(ds, pm),
                         Sections::encodeHardData(ds, pm), Sections::encodeInverseControl(ds, pm),
                         Sections::encodeOutputControl(ds, pm)};
  bool anyLater = false;
  for (const auto& section : later) {
    if (!section) {
      ds.setStatus(QDataStream::WriteFailed);
      return;
    }
    anyLater = anyLater || !section->isEmpty();
  }
  const auto anchor = Sections::encodeInitialConditions(ds, pm, anyLater);
  if (!anchor) {
    ds.setStatus(QDataStream::WriteFailed);
    return;
  }
  ds.writeRawData(anchor->constData(), anchor->size());
  for (const auto& section : later) ds.writeRawData(section->constData(), section->size());
}

// Wells: the record is a fixed header plus a name. Its load is silent: the GUI refreshes the wells after it.
static bool decodeWells(QDataStream& ds, ProjectContents& c) {
  {
    // In place and silent, as in newProject: the load is not an edit, and the GUI refreshes the wells after it
    const QSignalBlocker wellBlock(c.wellData.get());
    c.wellData->clear();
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
    c.wellData->directAddWell(well);
  }
  return true;
}

// Stresses, with the well assignments and their series. savedNodes validates the node ids of the saved grid.
static bool decodeStresses(QDataStream& ds, ProjectContents& c, qint64 savedNodes) {
  c.stressData->clearAll();

  // Healthy files need no index. Repairs share one label per well and the decoded name of each stress.
  std::unordered_map<int, QString> wellNames;
  const auto recordRepair = [&](int wellId, int stressId, const QString& stressName, QString detail) {
    if (c.repairs.empty()) {
      const auto& wells = c.wellData->getAllWells();
      wellNames.reserve(wells.size());
      for (const auto& well : wells) wellNames.try_emplace(well.id(), QString::fromStdString(well.name()));
    }
    const auto found = wellNames.find(wellId);
    c.repairs.push_back({wellId, stressId, found == wellNames.end() ? QStringLiteral("Unknown") : found->second,
                         stressName, std::move(detail)});
  };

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
    quint8 unusedActive; // Read for format compatibility and ignored: nothing acts on a stress being inactive
    ds >> unusedActive;

    Model::Stress stress;
    stress.id = id;
    stress.name = name.toStdString();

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
    // Smallest record: id, two flags, then an empty count for each series
    const int wellAssignBytes = 6 + 4 * static_cast<int>(Model::WellStressAssignment::series().size());
    if (!countFits(ds, numWellAssign, wellAssignBytes)) return false;
    for (qint32 j = 0; j < numWellAssign; ++j) {
      qint32 wellId;
      ds >> wellId;
      quint8 isActive, isMonitoring;
      ds >> isActive >> isMonitoring;

      Model::WellStressAssignment wa;
      wa.setWellId(wellId);
      wa.setActive(isActive != 0);
      wa.setMonitoring(isMonitoring != 0);

      std::vector<Model::TimeValue> values;
      for (const auto& s : Model::WellStressAssignment::series()) {
        if (!readTimeValues(ds, values)) return false;
        // Earlier builds saved any rows, so the load keeps the project: rows that break the rule or repeat a time
        // are left out (before the setter sorts, so a NaN time cannot reach the sort) and the user is told.
        if (const auto dropped = s.repair(values); dropped > 0) {
          recordRepair(wellId, id, name, QStringLiteral("%1 row(s) of %2 were dropped: invalid or repeated time, or invalid value")
                                         .arg(dropped).arg(QString::fromLatin1(s.name)));
        }
        s.write(wa, values);
      }
      // Across series, injection needs pumping: earlier builds could save injection data without it, so the load
      // drops that series and reports it instead of refusing the project.
      if (wa.dropInjectionWithoutPumping()) {
        recordRepair(wellId, id, name, QStringLiteral("Injection Concentration dropped: it had no pumping rates"));
      }

      stress.wellAssignments[wellId] = wa;
    }

    c.stressData->directAddStress(stress);
  }

  if (ds.status() != QDataStream::Ok)
    return false;

  // Restore current stress selection
  c.stressData->setCurrentStress(savedCurrentStressId);
  return true;
}

// Materials with their properties and estimation flags, then the cell assignments.
static bool decodeMaterials(QDataStream& ds, ProjectContents& c) {
  c.materialData->clearMaterials();
  c.materialData->clearCellAssignments();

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

    c.materialData->directAddMaterial(mat);
  }

  qint32 numCellAssign;
  ds >> numCellAssign;
  if (!countFits(ds, numCellAssign, 12)) return false;
  for (qint32 i = 0; i < numCellAssign; ++i) {
    qint64 cellId;
    qint32 matId;
    ds >> cellId >> matId;
    if (ds.status() != QDataStream::Ok) return false;
    c.materialData->assignMaterialToCell(static_cast<long>(cellId), matId);
  }
  return true;
}

// Boundary conditions with their flow and transport series.
static bool decodeBCs(QDataStream& ds, ProjectContents& c) {
  c.bcData->clearBCs();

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

    c.bcData->directAddBC(bc);
  }
  return true;
}

// Grid: size, origin, spacing and refinement, built in place. savedNodes is the node count of the grid as saved
// (refined numbering), for validating initial-condition ids; it stays 0 when the project has no grid.
static bool decodeGrid(QDataStream& ds, ProjectContents& c, qint64& savedNodes) {
  quint8 hasGrid = 0;
  ds >> hasGrid;
  if (ds.status() != QDataStream::Ok) return false;

  if (hasGrid) {
    qint32 nx, ny, nz;
    double originX, originY, originZ;
    ds >> nx >> ny >> nz >> originX >> originY >> originZ;
    if (ds.status() != QDataStream::Ok) return false;
    const auto baseCells = checkedGridProduct({nx, ny, nz}, kInteractiveGridSizeLimit);
    if (!baseCells) return false;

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
    // Cell counts and point ids are stored as int, including in GridBuilder's index arithmetic.
    const auto counts = checkedRefinedGridCounts({nx, ny, nz}, {xr, yr, zr}, std::numeric_limits<int>::max());
    if (!counts) return false;
    savedNodes = counts->nodes;
    const quint64 availableMemory = availableLoadMemory();
    const quint64 estimatedBytes =
        quint64(counts->cells) * (sizeof(Model::HydroPropertySet) + 128) +
        quint64(savedNodes) * 32 + quint64(*baseCells) * sizeof(Model::HydroPropertySet);
    if (availableMemory != 0 && estimatedBytes > availableMemory - availableMemory / 4) return false;

    // Build grid in place: views hold connections to this object (see newProject)
    c.gridData->clear();
    c.gridData->initialize(nx, ny, nz, xs, ys, zs);
    c.gridData->setOrigin(originX, originY, originZ);
    for (int i = 0; i < static_cast<int>(xr.size()); ++i)
      c.gridData->refineCellsInDirection('X', i, i, xr[i]);
    for (int i = 0; i < static_cast<int>(yr.size()); ++i)
      c.gridData->refineCellsInDirection('Y', i, i, yr[i]);
    for (int i = 0; i < static_cast<int>(zr.size()); ++i)
      c.gridData->refineCellsInDirection('Z', i, i, zr[i]);
    if (!rebuildGridMesh(*c.gridData)) return false;
    c.gridData->resizeCellProperties(static_cast<int>(counts->cells));

    qint32 numCellMats;
    ds >> numCellMats;
    if (!countFits(ds, numCellMats, 4)) return false;
    // Read for format compatibility and ignored: the Materials section below is authoritative.
    for (qint32 i = 0; i < numCellMats; ++i) {
      qint32 matId;
      ds >> matId;
    }
  } else {
    c.gridData->clear();
  }
  return true;
}

static bool decodeBody(QDataStream& ds, ProjectContents& c) {
  // ---- 1. Grid ----
  qint64 savedNodes = 0; // nodes of the grid as saved (refined numbering), for validating initial-condition ids
  if (!decodeGrid(ds, c, savedNodes)) return false;

  // ---- 2. Materials ----
  if (!decodeMaterials(ds, c)) return false;

  // ---- 3. Boundary Conditions ----
  if (!decodeBCs(ds, c)) return false;

  // ---- 4. Time Step Data ----
  if (!decodeTimeSteps(ds, c)) return false;

  // ---- 5. Wells ----
  if (!decodeWells(ds, c)) return false;

  // ---- 6. Stresses ----
  if (!decodeStresses(ds, c, savedNodes)) return false;

  // ---- 7. Model Settings ----
  // Always present (kProjectVersion 2 writes them): a body that ends here was cut, e.g. by a damaged
  // view offset, and must not load as "no settings" (it would keep the open project's settings).
  if (!decodeSettings(ds, c)) return false;

  // ---- 8. Optional sections ----
  // Written after the settings, in this order, each only when it has content. A body that ends after the settings
  // is an older file. A cut or damaged section fails the load (the scratch parse keeps the open project intact).
  if (!Sections::decodeInitialConditions(ds, c, savedNodes)) return false;
  auto nextSection = readProjectSection(ds);
  const bool hasRandomFields = nextSection == ProjectSection::RandomFields;
  if (hasRandomFields) {
    if (!Sections::decodeRandomFields(ds, c)) return false;
    nextSection = readProjectSection(ds);
  }
  if (ds.status() != QDataStream::Ok) return false;
  if (!hasRandomFields && c.gridData->isInitialized()) {
    const auto field = Model::MaterialData::fieldGridFor(c.gridData->nx(), c.gridData->ny(), c.gridData->nz(),
                                                         c.gridData->xSpacing(), c.gridData->ySpacing(),
                                                         c.gridData->zSpacing());
    if (!c.materialData->regenerateAllRandomFields(field)) return false;
  }
  // Restore material-derived values before applying saved per-cell overrides.
  refreshCellProperties(*c.gridData, *c.materialData, c.modelSettings);
  if (nextSection == ProjectSection::CellProperties) {
    if (!Sections::decodeCellProperties(ds, c)) return false;
    nextSection = readProjectSection(ds);
  }
  if (nextSection == ProjectSection::HardData) {
    if (!Sections::decodeHardData(ds, c)) return false;
    nextSection = readProjectSection(ds);
  }
  if (nextSection == ProjectSection::InverseControl) {
    if (!Sections::decodeInverseControl(ds, c)) return false;
    nextSection = readProjectSection(ds);
  }
  if (nextSection == ProjectSection::OutputControl) {
    if (!Sections::decodeOutputControl(ds, c)) return false;
    nextSection = readProjectSection(ds);
  }
  return !nextSection && ds.status() == QDataStream::Ok;
}

std::unique_ptr<ProjectContents> decodeProject(QDataStream& ds) {
  if (!ds.device() || ds.device()->isSequential()) return nullptr;
  try {
    auto contents = std::make_unique<ProjectContents>();
    if (!decodeBody(ds, *contents) || ds.status() != QDataStream::Ok) return nullptr;
    return contents;
  } catch (const std::exception&) {
    return nullptr;
  }
}

} // namespace Module

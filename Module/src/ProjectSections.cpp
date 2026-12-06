#include "ProjectSections.h"
#include "ProjectCodec.h"
#include "ProjectManager.h"
#include "CellProvenance.h"
#include "ProjectSection.h"
#include "GridData.h"
#include "HardData.h"
#include "MaterialData.h"
#include "TimeStepData.h"
#include <QDataStream>
#include <QIODevice>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <optional>

namespace Module {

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

// Bytes of one tagged section, written with the same stream settings as the project stream.
template <class Write>
QByteArray taggedSection(const QDataStream& like, const ProjectSection tag, Write write) {
  QByteArray bytes;
  QDataStream out(&bytes, QIODevice::WriteOnly);
  out.setVersion(like.version());
  out.setByteOrder(like.byteOrder());
  out.setFloatingPointPrecision(like.floatingPointPrecision());
  out << tag;
  write(out);
  return bytes;
}

// Every cell property a user set by hand, as (cell, property index, value), in cell order.
template <class Visit>
void visitCellOverrides(const ProjectManager& pm, const Visit& visit) {
  const auto baseCellId = pm.gridData().baseCellMap();
  const bool inverse = isInverseModel(pm.modelSettings());
  for (int cell = 0; cell < pm.gridData().cellPropertyCount(); ++cell) {
    const auto baseline = baseProperties(pm.materialData(), static_cast<int>(baseCellId(cell)),
                                         pm.materialData().getCellMaterialId(cell), inverse);
    const auto& actual = pm.gridData().cellProperties()[cell];
    const auto overridden = overriddenProperties(actual, pm.gridData().cellPropertyMask(cell), baseline);
    for (int index = 0; index < Model::HYDRO_PROPERTY_COUNT; ++index) {
      if (overridden[index]) visit(cell, index, actual.properties[index]);
    }
  }
}
} // namespace

namespace Sections {

std::optional<QByteArray> encodeInitialConditions(const QDataStream& like, const ProjectManager& pm,
                                                  const bool forced) {
  // Override ids use refined node numbering and must be valid for the saved grid.
  const auto ic = pm.initialConditionData().serialize();
  const Model::InitialConditionData::SerializedData defaults = Model::InitialConditionData().serialize();
  const long nodeCount = pm.gridData().isInitialized() ? pm.gridData().totalRefinedNodes() : 0;
  std::map<long, Model::State> overrides; // sorted: the file does not depend on hash order
  for (const auto& [nodeId, state] : ic.nodeOverrides) {
    if (!Model::InitialConditionData::isValidEntry(nodeId, state, nodeCount)) return std::nullopt;
    overrides.emplace(nodeId, state);
  }
  if (!Model::InitialConditionData::isValidUniform(ic.uniformHead, ic.uniformConcentration)) return std::nullopt;
  if (!forced && ic.uniformHead == defaults.uniformHead && ic.uniformConcentration == defaults.uniformConcentration &&
      overrides.empty()) {
    return QByteArray();
  }
  return taggedSection(like, ProjectSection::InitialConditions, [&](QDataStream& out) {
    out << ic.uniformHead << ic.uniformConcentration << static_cast<qint32>(overrides.size());
    for (const auto& [nodeId, state] : overrides) {
      out << static_cast<qint64>(nodeId);
      writeState(out, state);
    }
  });
}

std::optional<QByteArray> encodeRandomFields(const QDataStream& like, const ProjectManager& pm) {
  const auto& materials = pm.materialData().getAllMaterials();
  const auto randomFields = pm.materialData().cachedRandomFields();
  const bool needed = !randomFields.empty() ||
      std::any_of(materials.begin(), materials.end(), [](const auto& material) {
        return !material.isHomogeneous() && !material.getRandomProperties().empty();
      });
  const qint64 baseCells = pm.gridData().isInitialized()
      ? static_cast<qint64>(pm.gridData().nx()) * pm.gridData().ny() * pm.gridData().nz() : 0;
  for (const auto& field : randomFields) {
    if (static_cast<qint64>(field.values.size()) != baseCells ||
        !std::all_of(field.values.begin(), field.values.end(), [](double value) { return std::isfinite(value); })) {
      return std::nullopt;
    }
  }
  if (!needed) return QByteArray();
  // ponytail: the fields are copied into a buffer once while saving; stream straight to the file if that memory matters
  return taggedSection(like, ProjectSection::RandomFields, [&](QDataStream& out) {
    out << static_cast<qint32>(randomFields.size());
    for (const auto& field : randomFields) {
      out << static_cast<qint32>(field.materialId) << static_cast<qint32>(field.property)
          << static_cast<qint32>(field.values.size());
      for (const double value : field.values) out << value;
    }
  });
}

std::optional<QByteArray> encodeCellProperties(const QDataStream& like, const ProjectManager& pm) {
  qint64 count = 0;
  visitCellOverrides(pm, [&](int, int, const Model::RandomValue&) { ++count; });
  if (count > std::numeric_limits<qint32>::max()) return std::nullopt;
  if (count == 0) return QByteArray();
  return taggedSection(like, ProjectSection::CellProperties, [&](QDataStream& out) {
    out << static_cast<qint32>(count);
    visitCellOverrides(pm, [&](const int cell, const int index, const Model::RandomValue& value) {
      out << static_cast<qint32>(cell) << static_cast<quint8>(index) << static_cast<quint8>(value.isRandom)
          << value.mean << value.variance << static_cast<quint32>(value.seed)
          << static_cast<quint8>(value.covarianceType)
          << value.correlationScaleX << value.correlationScaleY << value.correlationScaleZ
          << static_cast<qint32>(value.property ? static_cast<int>(*value.property) : -1);
    });
  });
}

std::optional<QByteArray> encodeHardData(const QDataStream& like, const ProjectManager& pm) {
  if (pm.hardData().isEmpty()) return QByteArray();
  for (const auto& point : pm.hardData().getAllDataPoints()) {
    if (!point.isValid()) return std::nullopt;
    for (const auto property : kHardDataProperties) {
      if ((point.*property) && !std::isfinite(*(point.*property))) return std::nullopt;
    }
  }
  return taggedSection(like, ProjectSection::HardData, [&](QDataStream& out) {
    out << static_cast<qint32>(pm.hardData().count());
    for (const auto& point : pm.hardData().getAllDataPoints()) {
      out << point.x << point.y << point.z;
      quint32 mask = 0;
      for (int index = 0; index < kHardDataPropertyCount; ++index)
        if ((point.*kHardDataProperties[index]).has_value()) mask |= quint32(1) << index;
      out << mask;
      for (const auto property : kHardDataProperties)
        if (point.*property) out << *(point.*property);
    }
  });
}

std::optional<QByteArray> encodeInverseControl(const QDataStream& like, const ProjectManager& pm) {
  const auto& control = pm.modelSettings().inverseControl();
  if (!control.isValid()) return std::nullopt;
  if (control == Model::ModelSettings::InverseControl{}) return QByteArray();
  return taggedSection(like, ProjectSection::InverseControl, [&](QDataStream& out) {
    out << static_cast<qint32>(control.maxIterations) << control.varianceTolerance << control.headTolerance
        << control.conductivityStabilizer << control.headStabilizer << control.dynamicStabilizer
        << static_cast<quint8>(control.invertConductivity) << static_cast<quint8>(control.invertStorage);
  });
}

std::optional<QByteArray> encodeOutputControl(const QDataStream& like, const ProjectManager& pm) {
  const auto& steps = pm.timeStepData();
  if (!steps.hasChosenOutputMode() && steps.outputInterval() == Model::TimeStepData::DefaultOutputInterval)
    return QByteArray();
  if (!std::isfinite(steps.outputInterval())) return std::nullopt;
  return taggedSection(like, ProjectSection::OutputControl, [&](QDataStream& out) {
    // -1: no mode chosen yet, so the output times in the body decide it, as in older projects.
    out << static_cast<qint32>(steps.hasChosenOutputMode() ? static_cast<int>(steps.outputMode()) : -1)
        << steps.outputInterval();
  });
}

bool decodeInitialConditions(QDataStream& ds, ProjectContents& c, const qint64 savedNodes) {
  Model::InitialConditionData::SerializedData ic = Model::InitialConditionData().serialize();
  if (!ds.atEnd()) {
    if (readProjectSection(ds) != ProjectSection::InitialConditions) return false;
    qint32 count;
    ds >> ic.uniformHead >> ic.uniformConcentration >> count;
    // Smallest entry: node id (8) + field mask (1).
    if (ds.status() != QDataStream::Ok || count < 0 ||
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
  c.initialConditionData.deserialize(ic);
  if (!c.initialConditionData.isValid()) return false;
  return true;
}

bool decodeRandomFields(QDataStream& ds, ProjectContents& c) {
  qint32 count;
  ds >> count;
  const qint64 baseCells = c.gridData->isInitialized()
      ? static_cast<qint64>(c.gridData->nx()) * c.gridData->ny() * c.gridData->nz() : 0;
  if (ds.status() != QDataStream::Ok || count < 0 ||
      count > ds.device()->bytesAvailable() / 12 ||
      count > static_cast<qint64>(c.materialData->getAllMaterials().size()) * Model::HYDRO_PROPERTY_COUNT)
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
  if (!c.materialData->setCachedRandomFields(fields)) return false;
  return true;
}

bool decodeCellProperties(QDataStream& ds, ProjectContents& c) {
  qint32 count;
  ds >> count;
  constexpr qint64 recordBytes = 55;
  if (ds.status() != QDataStream::Ok || count <= 0 ||
      count > ds.device()->bytesAvailable() / recordBytes ||
      static_cast<qint64>(count) > static_cast<qint64>(c.gridData->cellPropertyCount()) * Model::HYDRO_PROPERTY_COUNT) {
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
    if (ds.status() != QDataStream::Ok || cell < 0 || cell >= c.gridData->cellPropertyCount() ||
        index >= Model::HYDRO_PROPERTY_COUNT || random > 1 || covariance > 2 || property < -1 ||
        property >= Model::HYDRO_PROPERTY_COUNT || std::pair<int, int>{cell, index} <= previous) return false;
    previous = {cell, index};
    value.isRandom = random != 0;
    value.seed = seed;
    value.covarianceType = static_cast<Model::CovarianceType>(covariance);
    if (property >= 0) value.property = static_cast<Model::HydroProperty>(property);
    auto properties = c.gridData->getCellProperties(cell);
    properties.properties[index] = value;
    c.gridData->setCellProperties(cell, properties);
    auto mask = c.gridData->cellPropertyMask(cell);
    mask.set(index);
    c.gridData->setCellPropertyMask(cell, mask);
  }
  return true;
}

bool decodeHardData(QDataStream& ds, ProjectContents& c) {
  qint32 count;
  ds >> count;
  if (ds.status() != QDataStream::Ok || count < 0 ||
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
    c.hardData->addDataPoint(point);
  }
  return true;
}

bool decodeInverseControl(QDataStream& ds, ProjectContents& c) {
  Model::ModelSettings::InverseControl inverse;
  qint32 iterations;
  quint8 invertK, invertSs;
  ds >> iterations >> inverse.varianceTolerance >> inverse.headTolerance
     >> inverse.conductivityStabilizer >> inverse.headStabilizer >> inverse.dynamicStabilizer
     >> invertK >> invertSs;
  if (ds.status() != QDataStream::Ok || invertK > 1 || invertSs > 1) return false;
  inverse.maxIterations = iterations;
  inverse.invertConductivity = invertK != 0;
  inverse.invertStorage = invertSs != 0;
  if (!inverse.isValid()) return false;
  c.modelSettings.setInverseControl(inverse);
  return true;
}

bool decodeOutputControl(QDataStream& ds, ProjectContents& c) {
  qint32 mode;
  double interval;
  ds >> mode >> interval;
  if (ds.status() != QDataStream::Ok || mode < -1 || mode > 2 || !std::isfinite(interval) || interval <= 0.0)
    return false;
  if (mode >= 0) c.timeStepData->setOutputMode(static_cast<Model::TimeStepData::OutputMode>(mode));
  c.timeStepData->setOutputInterval(interval);
  return true;
}

} // namespace Sections
} // namespace Module

#include <QtTest/QtTest>
#include "GridAxisEdit.h"
#include <QColor>
#include <QDataStream>
#include <QFile>
#include <QFileDevice>
#include <QTemporaryDir>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include "ProjectFile.h"
#include "ProjectCodec.h"
#include "CellEdit.h"
#include "ProjectManager.h"
#include "InitialConditionData.h"
#include "GridData.h"
#include "StressData.h"
#include "WellData.h"
#include "BoundaryConditionData.h"
#include "MaterialData.h"
#include "HardData.h"
#include <vtkUnstructuredGrid.h>

// .vsp save/load through the production Module::saveProjectFile / loadProjectFile
// (magic, version, offsets, body, atomic write), no GUI.
class TstVspRoundTrip : public QObject {
    Q_OBJECT

private:
    using Err = Module::ProjectLoadError;
    using SaveErr = Module::ProjectSaveError;

    static QByteArray readAll(const QString& path) {
        QFile f(path);
        if (!f.open(QFile::ReadOnly)) return {};
        return f.readAll();
    }

    static QString example(const QString& name) {
        return QString::fromUtf8(VSAFT_EXAMPLES_DIR) + "/" + name;
    }

    // Writes raw bytes to a temp file and loads it. Only for corrupt-file cases, which a save cannot produce.
    Module::ProjectLoadResult loadBytes(const QByteArray& bytes) {
        const QString path = dir_.filePath("case.vsp");
        QFile f(path);
        [&] { QVERIFY(f.open(QFile::WriteOnly | QFile::Truncate)); }();
        f.write(bytes);
        f.close();
        return Module::loadProjectFile(path);
    }

    // A good file saved by the real writer, with a view block when withView.
    QByteArray savedBytes(bool withView) {
        const QString path = dir_.filePath("good.vsp");
        const auto saved = Module::saveProjectFile(path, withView ? QByteArray("VIEWBLOCK") : QByteArray());
        [&] { QVERIFY2(saved.ok(), "good save failed"); }();
        return readAll(path);
    }

    // Replaces the header (magic, version, view offset) of a saved file: the corruption helper.
    static QByteArray withHeader(const QByteArray& file, quint32 magic, quint16 version, quint64 offset) {
        QByteArray h;
        QDataStream ds(&h, QIODevice::WriteOnly);
        ds << magic << version << offset;
        return h + file.mid(Module::kProjectHeaderBytes);
    }

    // The grid block's cell-material list: kept in the file so earlier releases can read it.
    struct GridMaterialSlot {
        qint64 start = 0;  // offset of the count
        qint64 end = 0;    // offset just past the last entry
        QList<qint32> values;
    };

    static GridMaterialSlot gridMaterialSlot(const QByteArray& file) {
        GridMaterialSlot slot;
        QDataStream ds(file);
        ds.skipRawData(Module::kProjectHeaderBytes + 1 + 3 * 4 + 3 * 8);
        for (int axis = 0; axis < 3; ++axis) { qint32 n; ds >> n; ds.skipRawData(n * 8); }
        for (int axis = 0; axis < 3; ++axis) { qint32 n; ds >> n; ds.skipRawData(n); }
        slot.start = file.size() - ds.device()->bytesAvailable();
        qint32 n; ds >> n;
        for (qint32 i = 0; i < n; ++i) { qint32 v; ds >> v; slot.values << v; }
        slot.end = file.size() - ds.device()->bytesAvailable();
        return slot;
    }

    static QByteArray withGridMaterialSlot(const QByteArray& file, const QList<qint32>& values) {
        const auto old = gridMaterialSlot(file);
        QByteArray slot;
        QDataStream ds(&slot, QIODevice::WriteOnly);
        ds << qint32(values.size());
        for (qint32 v : values) ds << v;
        return file.left(old.start) + slot + file.mid(old.end);
    }


    // ---- initial conditions: optional trailing section of the body ----

    // A 2x1x1 grid (12 nodes) with a non-default uniform state and two overrides, one with every field set.
    static void setUpInitialConditions() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        auto& ic = pm.initialConditionData();
        ic.setUniformHead(37.5);
        ic.setUniformConcentration(2.0);
        Model::State full;
        full.setHead(11.0);
        full.setFlux(0.5);
        full.setConcentration(3.0);
        full.setSoluteFlux(4.0);
        full.setPressureHead(-2.5);
        full.setWaterContent(0.3);
        ic.setNodeState(3, full);
        Model::State headOnly;
        headOnly.setHead(22.0);
        ic.setNodeState(11, headOnly);
    }

    static void verifyInitialConditions() {
        const auto& ic = Module::ProjectManager::instance().initialConditionData();
        QCOMPARE(ic.uniformHead(), 37.5);
        QCOMPARE(ic.uniformConcentration(), 2.0);
        QCOMPARE(ic.overrideCount(), size_t(2));
        const auto full = ic.getNodeState(3);
        QCOMPARE(full.head().value_or(-1), 11.0);
        QCOMPARE(full.flux().value_or(-1), 0.5);
        QCOMPARE(full.concentration().value_or(-1), 3.0);
        QCOMPARE(full.soluteFlux().value_or(-1), 4.0);
        QCOMPARE(full.pressureHead().value_or(0), -2.5);
        QCOMPARE(full.waterContent().value_or(-1), 0.3);
        QCOMPARE(ic.getNodeHead(11), 22.0);
    }

    QTemporaryDir dir_;

private slots:
    // Guards the settings block layout before its encode and decode are paired: every field gets a distinct value
    // (so a swap of same-typed fields shows), and the legacy slots stay where older builds read them.
    void settingsBlockRoundTripsAndKeepsItsLegacySlots() {
        using S = Model::ModelSettings;
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.updateTimeStepSettings(0.25, 3.5, 1.5, 90.0, 7));
        auto s = pm.modelSettings();
        s.setTitle("distinct");
        s.setSimulationType(S::SimulationType::SteadyFlowTransientTransport);
        s.setModelType(S::ModelType::Forward);
        s.setIsPicard(false);
        s.setStorageScheme(1);
        s.setIsConstantConductivity(false);
        s.setMaxIterations(37);
        s.setHeadTolerance(0.0031);
        s.setIsPressureHead(false);
        s.setTracePulse(true);
        s.setPartitioning(1.25);
        s.setForwardRate(2.5);
        s.setBackwardRate(3.75);
        s.setEquilibrium(4.5);
        s.setDecay(5.125);
        pm.updateModelSettings(s);
        const auto bytes = savedBytes(false);
        QVERIFY(!bytes.isEmpty());

        // The settings block repeats the time-step values (section 4 holds the first copy), so the last copy is
        // the legacy slots: five time-step values, two flags, five transport values, four unused output slots.
        QByteArray pattern;
        QDataStream(&pattern, QIODevice::WriteOnly) << 0.25 << 3.5 << 1.5 << 90.0 << qint32(7);
        const auto slotStart = bytes.lastIndexOf(pattern);
        QVERIFY(slotStart > 0);
        QVERIFY(bytes.indexOf(pattern) < slotStart); // section 4's own copy comes first
        QDataStream tail(bytes.mid(slotStart));
        double a, b, c, d;
        qint32 reduction;
        tail >> a >> b >> c >> d >> reduction;
        QCOMPARE(a, 0.25);
        QCOMPARE(b, 3.5);
        QCOMPARE(c, 1.5);
        QCOMPARE(d, 90.0);
        QCOMPARE(reduction, 7);
        tail.skipRawData(2 + 40);
        QString dirSlot;
        quint8 vtk, tecplot;
        qint32 interval;
        tail >> dirSlot >> vtk >> tecplot >> interval;
        QVERIFY(dirSlot.isEmpty());
        QCOMPARE(int(vtk), 1);
        QCOMPARE(int(tecplot), 0);
        QCOMPARE(interval, 10);

        pm.newProject();
        QVERIFY(Module::loadProjectFile(dir_.filePath("good.vsp")).ok());
        const auto& r = pm.modelSettings();
        QCOMPARE(r.title(), QString("distinct"));
        QCOMPARE(int(r.simulationType()), int(S::SimulationType::SteadyFlowTransientTransport));
        QCOMPARE(int(r.modelType()), int(S::ModelType::Forward));
        QVERIFY(!r.isPicard());
        QCOMPARE(r.storageScheme(), 1);
        QVERIFY(!r.isConstantConductivity());
        QCOMPARE(r.maxIterations(), 37);
        QCOMPARE(r.headTolerance(), 0.0031);
        QVERIFY(!r.isPressureHead());
        QVERIFY(r.tracePulse());
        QCOMPARE(r.partitioning(), 1.25);
        QCOMPARE(r.forwardRate(), 2.5);
        QCOMPARE(r.backwardRate(), 3.75);
        QCOMPARE(r.equilibrium(), 4.5);
        QCOMPARE(r.decay(), 5.125);
        QCOMPARE(pm.timeStepData().reductionFactor(), 7);
    }

    // Saves the open project, resets it and loads the file back. Returns false at the first failed step.
    bool saveAndReload(const char* file) {
        const QString path = dir_.filePath(file);
        if (!Module::saveProjectFile(path, QByteArray()).ok()) return false;
        Module::ProjectManager::instance().newProject();
        return Module::loadProjectFile(path).ok();
    }

    // The wells, materials, BCs, minimal-record, variable-grid and stresses tests below guard the mandatory blocks.
    // Each saves and loads a project through the production writer and reader and compares values (not literal bytes),
    // giving every field a distinct value so a swapped or dropped field shows after the round trip.
    void wellsRoundTripWithDistinctValues() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::WellDefinition a;
        a.setName("wellA");
        a.setX(1.5);
        a.setY(2.25);
        a.setZ(-3.125);
        Model::WellDefinition b;
        b.setName("wellB");
        b.setX(-4.5);
        b.setY(8.75);
        b.setZ(0.0625);
        const int idA = pm.addWell(a);
        const int idB = pm.addWell(b);
        QVERIFY(idA != idB);
        QVERIFY(saveAndReload("wells.vsp"));

        const auto wells = pm.wellData().getAllWells();
        QCOMPARE(int(wells.size()), 2);
        for (const auto& w : wells) {
            QVERIFY(w.id() == idA || w.id() == idB);
            const bool isA = w.id() == idA;
            QCOMPARE(QString::fromStdString(w.name()), QString(isA ? "wellA" : "wellB"));
            QCOMPARE(w.x(), isA ? 1.5 : -4.5);
            QCOMPARE(w.y(), isA ? 2.25 : 8.75);
            QCOMPARE(w.z(), isA ? -3.125 : 0.0625);
        }
    }

    void materialsRoundTripWithDistinctValues() {
        using HP = Model::HydroProperty;
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::MaterialDefinition mat(0, "matA");
        mat.setColor(QColor(10, 20, 30, 40));
        mat.setHomogeneous(false);
        mat.setConstitutiveModel(Model::ConstitutiveModel::Gardner);
        mat.setProperty(HP::Kx, 2.5);
        mat.setProperty(HP::Ky, Model::RandomValue(1.25, 0.5, 777, Model::CovarianceType::Exponential, 1.0, 2.0, 3.0));
        mat.setPropertyEstimation(HP::Ky, true);
        const int matId = pm.addMaterial(mat);
        pm.materialData().assignMaterialToCell(5, matId);
        QVERIFY(saveAndReload("materials.vsp"));

        // newProject adds a default material, so find ours by id rather than counting.
        const auto mats = pm.materialData().getAllMaterials();
        const auto found = std::find_if(mats.begin(), mats.end(), [&](const auto& x) { return x.id() == matId; });
        QVERIFY(found != mats.end());
        const auto& m = *found;
        QCOMPARE(QString::fromStdString(m.name()), QString("matA"));
        QVERIFY(m.color() == QColor(10, 20, 30, 40));
        QVERIFY(!m.isHomogeneous());
        QVERIFY(m.constitutiveModel() == Model::ConstitutiveModel::Gardner);
        QVERIFY(!m.properties().at(HP::Kx).isRandom);
        QCOMPARE(m.properties().at(HP::Kx).mean, 2.5);
        const auto& ky = m.properties().at(HP::Ky);
        QVERIFY(ky.isRandom);
        QCOMPARE(ky.mean, 1.25);
        QCOMPARE(ky.variance, 0.5);
        QCOMPARE(ky.seed, quint32(777));
        QVERIFY(ky.covarianceType == Model::CovarianceType::Exponential);
        QCOMPARE(ky.correlationScaleX, 1.0);
        QCOMPARE(ky.correlationScaleY, 2.0);
        QCOMPARE(ky.correlationScaleZ, 3.0);
        const auto& flags = m.getEstimationFlags();
        QVERIFY(flags.at(HP::Ky));
        QVERIFY(flags.count(HP::Kx) == 0 || !flags.at(HP::Kx)); // an unset flag has no entry
        QCOMPARE(pm.materialData().getCellMaterialId(5), matId);
    }

    void boundaryConditionsRoundTripWithDistinctValues() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();

        Model::BoundaryCondition head("headA", Model::BCType::Head);
        head.getFlowBC().active = true;
        head.getFlowBC().values.clear();
        head.getFlowBC().values[0.0] = 5.0;
        head.getFlowBC().values[2.0] = 7.0;
        const int headId = pm.addBC(head);
        QVERIFY(headId > 0);

        // Concentration uses the transport side, so that side must be the active one or addBC refuses the BC.
        Model::BoundaryCondition bc("bcA", Model::BCType::Concentration);
        bc.setColor(11, 22, 33);
        bc.getFlowBC().active = false;
        bc.getFlowBC().values[0.5] = 4.0;
        bc.getTransportBC().active = true;
        bc.getTransportBC().values[1.5] = 6.0;
        const int bcId = pm.addBC(bc);
        QVERIFY(bcId > 0);
        QVERIFY(bcId != headId);
        // A new BC already holds a default series entry, so compare against the counts that were saved.
        const auto* stored = pm.bcData().getBC(bcId);
        QVERIFY(stored);
        const int flowCountSaved = int(stored->getFlowBC().values.size());
        const int transCountSaved = int(stored->getTransportBC().values.size());
        QVERIFY(saveAndReload("bcs.vsp"));

        QCOMPARE(int(pm.bcData().getAllBCs().size()), 2);
        const auto* h = pm.bcData().getBC(headId);
        QVERIFY(h);
        QCOMPARE(QString::fromStdString(h->getName()), QString("headA"));
        QVERIFY(h->getType() == Model::BCType::Head);
        QVERIFY(h->getFlowBC().active);
        QCOMPARE(int(h->getFlowBC().values.size()), 2);
        QCOMPARE(h->getFlowBC().values.at(0.0), 5.0);
        QCOMPARE(h->getFlowBC().values.at(2.0), 7.0);

        const auto* loaded = pm.bcData().getBC(bcId);
        QVERIFY(loaded);
        QCOMPARE(QString::fromStdString(loaded->getName()), QString("bcA"));
        QVERIFY(loaded->getType() == Model::BCType::Concentration);
        unsigned char r, g, blue;
        loaded->getColor(r, g, blue);
        QCOMPARE(int(r), 11);
        QCOMPARE(int(g), 22);
        QCOMPARE(int(blue), 33);
        QVERIFY(!loaded->getFlowBC().active);
        QCOMPARE(int(loaded->getFlowBC().values.size()), flowCountSaved);
        QCOMPARE(loaded->getFlowBC().values.at(0.5), 4.0);
        QVERIFY(loaded->getTransportBC().active);
        QCOMPARE(int(loaded->getTransportBC().values.size()), transCountSaved);
        QCOMPARE(loaded->getTransportBC().values.at(1.5), 6.0);
    }

    // Guards the empty-value path: an empty well name and material name, no stress assignments, still load, and a
    // default well is exactly the 32 bytes the decoder's countFits minimum assumes (id 4 + name 4 + x, y, z 24).
    // Materials and BCs cannot be reduced to their countFits floors through ProjectManager (properties come
    // pre-filled; an empty BC name is refused), so those two minimums stay a comment-only sum.
    void minimalMandatoryRecordsRoundTrip() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int wellId = pm.addWell(Model::WellDefinition());
        pm.addMaterial(Model::MaterialDefinition(0, ""));
        const int wells = int(pm.wellData().getAllWells().size());
        const int materials = int(pm.materialData().getAllMaterials().size());

        QVERIFY(saveAndReload("minimal.vsp"));
        QCOMPARE(int(pm.wellData().getAllWells().size()), wells);
        QCOMPARE(int(pm.materialData().getAllMaterials().size()), materials);
        const auto* well = pm.wellData().getWell(wellId);
        QVERIFY(well);
        QVERIFY(well->name().empty());
        QCOMPARE(well->x(), 0.0);

        // One more default well adds exactly one minimal record.
        const qint64 loadedSize = readAll(dir_.filePath("minimal.vsp")).size();
        pm.addWell(Model::WellDefinition());
        QCOMPARE(qint64(savedBytes(false).size()) - loadedSize, qint64(32));
    }

    // The grid block with non-uniform spacing and a non-zero origin, so a swapped axis or dropped entry shows.
    void variableGridRoundTrips() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const std::vector<double> xs{1.0, 2.5, 0.5};
        const std::vector<double> ys{3.0, 0.25};
        const std::vector<double> zs{4.0};
        QVERIFY(pm.createVariableGrid(xs, ys, zs, 10.0, 20.0, -30.0));
        QVERIFY(saveAndReload("grid.vsp"));

        const auto& grid = pm.gridData();
        QCOMPARE(grid.nx(), 3);
        QCOMPARE(grid.ny(), 2);
        QCOMPARE(grid.nz(), 1);
        QCOMPARE(grid.xSpacing(), xs);
        QCOMPARE(grid.ySpacing(), ys);
        QCOMPARE(grid.zSpacing(), zs);
        QCOMPARE(grid.originX(), 10.0);
        QCOMPARE(grid.originY(), 20.0);
        QCOMPARE(grid.originZ(), -30.0);
    }

    // The stresses block: two stresses that differ in their BC nodes and share a well assignment with pumping, measured
    // heads and monitoring, plus the saved current stress.
    void stressesRoundTripWithAssignments() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));
        Model::WellDefinition well;
        well.setName("wellS");
        const int wellId = pm.addWell(well);
        Model::BoundaryCondition head("headS", Model::BCType::Head);
        head.getFlowBC().active = true;
        head.getFlowBC().values.clear();
        head.getFlowBC().values[0.0] = 5.0;
        const int bcId = pm.addBC(head);
        QVERIFY(wellId > 0 && bcId > 0);

        const int firstStress = pm.stressData().getCurrentStressId();
        {
            auto* s = pm.stressData().getStress(firstStress);
            s->name = "StressA";
            s->assignBCToNode(3, bcId);
            s->assignBCToNode(7, bcId);
            Model::WellStressAssignment wa;
            wa.setPumpingRates({{0.0, -1.5}, {2.0, -2.5}});
            wa.setMeasuredHeads({{1.0, 9.5}});
            wa.setMonitoring(true);
            s->assignWell(wellId, wa);
        }
        const int secondStress = pm.duplicateStress(firstStress);
        QVERIFY(secondStress > 0);
        {
            auto* s = pm.stressData().getStress(secondStress);
            s->name = "StressB";
            s->nodeBCAssignments.clear();
            s->assignBCToNode(5, bcId);
        }
        pm.stressData().setCurrentStress(secondStress);
        QVERIFY(saveAndReload("stresses.vsp"));

        const auto& stresses = pm.stressData().getAllStresses();
        QCOMPARE(stresses.size(), std::size_t(2));
        QCOMPARE(pm.stressData().getCurrentStressId(), secondStress);
        const auto* a = pm.stressData().getStress(firstStress);
        const auto* b = pm.stressData().getStress(secondStress);
        QVERIFY(a && b);
        QCOMPARE(a->name, std::string("StressA"));
        QCOMPARE(b->name, std::string("StressB"));
        QCOMPARE(a->nodeBCAssignments, (std::map<long, int>{{3, bcId}, {7, bcId}}));
        QCOMPARE(b->nodeBCAssignments, (std::map<long, int>{{5, bcId}}));
        for (const auto* s : {a, b}) {
            const auto* wa = s->getWellAssignment(wellId);
            QVERIFY(wa);
            QVERIFY(wa->isMonitoring());
            QCOMPARE(wa->pumpingRates(), (std::vector<Model::TimeValue>{{0.0, -1.5}, {2.0, -2.5}}));
            QCOMPARE(wa->measuredHeads(), (std::vector<Model::TimeValue>{{1.0, 9.5}}));
        }
    }

    void hardDataSurvivesSaveAndLoad() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint point;
        point.x = 1.25;
        point.y = -2.0;
        point.z = 3.5;
        point.porosity = 0.25;
        point.distributionCoefficient = 4.5;
        pm.hardData().addDataPoint(point);
        QVERIFY(pm.isDirty());
        const QString path = dir_.filePath("hard-data.vsp");
        QVERIFY(Module::saveProjectFile(path, QByteArray("VIEWBLOCK")).ok());
        pm.newProject();
        const auto loaded = Module::loadProjectFile(path);
        QVERIFY(loaded.ok());
        QCOMPARE(loaded.viewBlock, QByteArray("VIEWBLOCK"));
        QCOMPARE(pm.hardData().count(), 1);
        const auto* restored = pm.hardData().getDataPoint(0);
        QCOMPARE(restored->x, 1.25);
        QCOMPARE(restored->y, -2.0);
        QCOMPARE(restored->z, 3.5);
        QCOMPARE(restored->porosity.value_or(-1), 0.25);
        QCOMPARE(restored->distributionCoefficient.value_or(-1), 4.5);
        QVERIFY(!restored->specificStorage.has_value());
    }

    // A project needs at least one stress to run, so a file with none is refused and the open project is kept.
    void fileWithNoStressesIsRefused() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        pm.stressData().clearAll();
        const QString path = dir_.filePath("no-stress.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        const int openId = pm.stressData().getAllStresses().front().id;
        pm.stressData().getStress(openId)->name = "StillOpen";
        QCOMPARE(Module::loadProjectFile(path).error, Err::NoStresses);
        QCOMPARE(pm.stressData().getAllStresses().size(), std::size_t(1));
        QCOMPARE(pm.stressData().getAllStresses().front().name, std::string("StillOpen"));
    }

    void editDuringReplacementNotificationRemainsDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const QString path = dir_.filePath("notification-edit.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        bool edited = false;
        const auto connection = connect(&pm, &Module::ProjectManager::projectReplaced, this, [&] {
            if (!edited) {
                edited = true;
                Model::HardDataPoint point;
                point.x = 42.0;
                pm.hardData().addDataPoint(point);
            }
        });
        const auto result = Module::loadProjectFile(path);
        disconnect(connection);
        QVERIFY(result.ok());
        QVERIFY(edited);
        QCOMPARE(pm.hardData().count(), 1);
        QVERIFY(pm.isDirty());
    }

    void truncatedHardDataPreservesOpenProject() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint saved;
        saved.x = 10.0;
        saved.porosity = 0.3;
        pm.hardData().addDataPoint(saved);
        QByteArray bytes = savedBytes(false);
        bytes.chop(1);
        pm.hardData().clear();
        Model::HardDataPoint current;
        current.x = 42.0;
        pm.hardData().addDataPoint(current);
        QVERIFY(pm.isDirty());
        QCOMPARE(loadBytes(bytes).error, Err::BadBody);
        QCOMPARE(pm.hardData().count(), 1);
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 42.0);
        QVERIFY(pm.isDirty());
    }

    void corruptHardDataAndInvalidSavePreserveExistingData() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint point;
        point.x = 12.0;
        pm.hardData().addDataPoint(point);
        const QString path = dir_.filePath("hard-valid.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        const QByteArray original = readAll(path);
        const auto tag = original.lastIndexOf("HARD");
        QVERIFY(tag >= 0);
        QByteArray invalidMask = original;
        invalidMask[tag + 4 + 4 + 24] = char(0x80);
        QCOMPARE(loadBytes(invalidMask).error, Err::BadBody);
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 12.0);
        QVERIFY(!pm.isDirty());
        QByteArray invalidCount = original;
        invalidCount[tag + 4] = char(0x7f);
        QCOMPARE(loadBytes(invalidCount).error, Err::BadBody);
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 12.0);
        point.x = std::numeric_limits<double>::infinity();
        pm.hardData().updateDataPoint(0, point);
        QVERIFY(!Module::saveProjectFile(path, {}).ok());
        QCOMPARE(readAll(path), original);
        QVERIFY(pm.isDirty());
    }

    void allHardDataMeasurementsRoundTrip() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint point;
        const auto& props = Model::allHydroProperties();
        for (size_t index = 0; index < props.size(); ++index) point.value(props[index]) = (index + 1) / 100.0;
        pm.hardData().addDataPoint(point);
        const QString path = dir_.filePath("all-hard-data.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(path).ok());
        QCOMPARE(pm.hardData().count(), 1);
        for (size_t index = 0; index < props.size(); ++index)
            QCOMPARE(pm.hardData().getDataPoint(0)->value(props[index]).value_or(-1), (index + 1) / 100.0);
    }

    void hardDataCsvStillImportsAndExports() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint point;
        point.x = 3.0;
        point.porosity = 0.25;
        point.specificStorage = 0.005;
        pm.hardData().addDataPoint(point);
        const auto path = dir_.filePath("hard.csv").toStdString();
        std::string error;
        QVERIFY(pm.hardData().exportToCSV(path, error));
        pm.newProject();
        QVERIFY(pm.hardData().importFromCSV(path, error));
        QCOMPARE(pm.hardData().count(), 1);
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 3.0);
        QCOMPARE(pm.hardData().getDataPoint(0)->porosity.value_or(-1), 0.25);
        QCOMPARE(pm.hardData().getDataPoint(0)->specificStorage.value_or(-1), 0.005);
        QVERIFY(pm.isDirty());
    }

    void hardDataCsvKeepsAllTwentyProperties() {
        Model::HardData source;
        Model::HardDataPoint point;
        point.x = 1.5; point.y = 2.5; point.z = 3.5;
        const auto& props = Model::allHydroProperties();
        for (size_t index = 0; index < props.size(); ++index) point.value(props[index]) = (index + 1) / 100.0;
        source.addDataPoint(point);
        Model::HardDataPoint sparse; // unmeasured properties stay unmeasured
        sparse.value(Model::HydroProperty::Kx) = 0.5;
        source.addDataPoint(sparse);
        const auto path = dir_.filePath("all-props.csv").toStdString();
        std::string error;
        QVERIFY(source.exportToCSV(path, error));

        Model::HardData loaded;
        QVERIFY2(loaded.importFromCSV(path, error), error.c_str());
        QCOMPARE(loaded.count(), 2);
        for (size_t index = 0; index < props.size(); ++index)
            QCOMPARE(loaded.getDataPoint(0)->value(props[index]).value_or(-1), (index + 1) / 100.0);
        QCOMPARE(loaded.getDataPoint(1)->value(Model::HydroProperty::Kx).value_or(-1), 0.5);
        QVERIFY(!loaded.getDataPoint(1)->value(Model::HydroProperty::Porosity).has_value());
    }

    void hardDataCsvStillReadsFilesWithTheOldHeader() {
        const auto path = dir_.filePath("old-hard.csv").toStdString();
        {
            std::ofstream file(path);
            file << "X,Y,Z,HydraulicConductivity,Porosity,SpecificStorage,Transmissivity,HydraulicHead\n"
                 << "3,4,5,0.25,0.005,,\n";
        }
        Model::HardData loaded;
        std::string error;
        QVERIFY2(loaded.importFromCSV(path, error), error.c_str());
        QCOMPARE(loaded.count(), 1);
        QCOMPARE(loaded.getDataPoint(0)->porosity.value_or(-1), 0.25);
        QCOMPARE(loaded.getDataPoint(0)->specificStorage.value_or(-1), 0.005);
        QVERIFY(!loaded.getDataPoint(0)->value(Model::HydroProperty::Kx).has_value());
    }

    void badHardDataCsvChangesNothing_data() {
        QTest::addColumn<QString>("content");
        QTest::newRow("bad number") << "X,Y,Z,Porosity\n1,2,3,0.2\n4,5,six,0.3\n";
        QTest::newRow("header only") << "X,Y,Z,Porosity\n";
        QTest::newRow("empty file") << "";
        QTest::newRow("unknown column") << "X,Y,Z,Banana\n1,2,3,0.2\n";
        QTest::newRow("missing coordinates") << "Porosity,Ss\n0.2,0.1\n";
        QTest::newRow("invalid point") << "X,Y,Z,Porosity\n1,2,3,2.5\n";
        QTest::newRow("nan in Kx") << "X,Y,Z,Kx\n1,2,3,nan\n";
        QTest::newRow("inf in Kx") << "X,Y,Z,Kx\n1,2,3,inf\n";
        QTest::newRow("negative Kx") << "X,Y,Z,Kx\n1,2,3,-0.5\n";
        QTest::newRow("negative last column") << "X,Y,Z,Kx,DistributionCoef\n1,2,3,0.5,-1\n";
        QTest::newRow("repeated column") << "X,Y,Z,Porosity,Porosity\n1,2,3,0.2,0.3\n";
        QTest::newRow("repeated column, other case") << "X,Y,Z,Porosity,porosity\n1,2,3,0.2,0.3\n";
    }

    void hardDataCsvAcceptsBomAndLowercaseHeaders_data() {
        QTest::addColumn<QByteArray>("content"); // bytes, so the BOM is really written
        QTest::newRow("utf-8 bom") << QByteArray("\xEF\xBB\xBF" "X,Y,Z,Porosity\n1,2,3,0.2\n");
        QTest::newRow("lowercase") << QByteArray("x,y,z,porosity\n1,2,3,0.2\n");
        QTest::newRow("legacy header, lowercase and spaced")
            << QByteArray("x, y, z, hydraulicconductivity, porosity, specificstorage, transmissivity, hydraulichead\n1,2,3,0.2,,,,\n");
        QTest::newRow("legacy header with bom")
            << QByteArray("\xEF\xBB\xBF" "X,Y,Z,HydraulicConductivity,Porosity,SpecificStorage,Transmissivity,HydraulicHead\n1,2,3,0.2,,,,\n");
    }

    void hardDataCsvAcceptsBomAndLowercaseHeaders() {
        QFETCH(QByteArray, content);
        const auto path = dir_.filePath("variant-header.csv").toStdString();
        {
            std::ofstream file(path, std::ios::binary);
            file.write(content.constData(), content.size());
        }
        Model::HardData data;
        std::string error;
        QVERIFY2(data.importFromCSV(path, error), error.c_str());
        QCOMPARE(data.count(), 1);
        QCOMPARE(data.getDataPoint(0)->porosity.value_or(-1), 0.2);
    }

    void failedHardDataImportLeavesProjectCleanAndDataIntact() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint existing;
        existing.x = 9.0;
        pm.hardData().addDataPoint(existing);
        pm.markClean();
        const auto path = dir_.filePath("bad-pm-hard.csv").toStdString();
        {
            std::ofstream file(path);
            file << "X,Y,Z,Porosity\n1,2,six,0.2\n";
        }
        std::string error;
        QVERIFY(!pm.importHardDataFromCSV(path, error));
        QVERIFY(!error.empty());
        QVERIFY(!pm.isDirty());
        QCOMPARE(pm.hardData().count(), 1);
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 9.0);
    }

    void badHardDataCsvChangesNothing() {
        QFETCH(QString, content);
        Model::HardData data;
        Model::HardDataPoint existing;
        existing.x = 9.0;
        data.addDataPoint(existing);
        const auto path = dir_.filePath("bad-hard.csv").toStdString();
        {
            std::ofstream file(path);
            file << content.toStdString();
        }
        std::string error;
        bool imported = true;
        QVERIFY_THROWS_NO_EXCEPTION(imported = data.importFromCSV(path, error));
        QVERIFY(!imported);
        QVERIFY(!error.empty());
        QCOMPARE(data.count(), 1);
        QCOMPARE(data.getDataPoint(0)->x, 9.0);
    }

    void clearedRandomFieldsStayClearedAfterReload() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(4, 1, 1, 1.0, 1.0, 1.0));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        QVERIFY(pm.updateMaterial(id, material));
        pm.materialData().clearAllRandomFields();
        const QString path = dir_.filePath("cleared-random-field.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(path).ok());
        QCOMPARE(pm.materialData().getCellPropertyValue(0, id, Model::HydroProperty::Kx, false), 1e-3);
        QVERIFY(pm.materialData().cachedRandomFields().empty());
    }

    void generatedRandomFieldSurvivesSaveAndLoad() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(4, 1, 1, 1.0, 1.0, 1.0));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        QVERIFY(pm.updateMaterial(id, material));
        QVERIFY(pm.materialData().generateRandomFieldForSingleProperty(id, Model::HydroProperty::Kx,
                                                                        4, 1, 1, 3.0, 1.0, 1.0));
        std::vector<double> values;
        for (int cell = 0; cell < 4; ++cell)
            values.push_back(pm.materialData().getCellPropertyValue(cell, id, Model::HydroProperty::Kx, false));
        const QString path = dir_.filePath("random-field.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(path).ok());
        for (int cell = 0; cell < 4; ++cell)
            QCOMPARE(pm.materialData().getCellPropertyValue(cell, id, Model::HydroProperty::Kx, false), values[cell]);
        QByteArray truncated = readAll(path);
        truncated.chop(1);
        QCOMPARE(loadBytes(truncated).error, Err::BadBody);
        QCOMPARE(pm.materialData().getCellPropertyValue(0, id, Model::HydroProperty::Kx, false), values[0]);
    }

    // A file from before the random-field section regenerates its fields from the material seeds on load.
    void fileWithoutRandomFieldSectionRegeneratesFields() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(4, 1, 1, 1.0, 1.0, 1.0));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        QVERIFY(pm.updateMaterial(id, material));
        const auto expected = pm.materialData().cachedRandomFields();
        QCOMPARE(expected.size(), size_t(1));

        // No cells assigned, so the random-field section is the last one: cut it off and point the header at the end.
        const QByteArray saved = savedBytes(false);
        const qsizetype section = saved.indexOf(QByteArray("RFLD"));
        QVERIFY(section > Module::kProjectHeaderBytes);
        const QByteArray older = saved.left(section);
        pm.newProject();
        QCOMPARE(loadBytes(withHeader(older, Module::kProjectMagic, Module::kProjectVersion, older.size())).error,
                 Err::None);

        const auto fields = pm.materialData().cachedRandomFields();
        QCOMPARE(fields.size(), size_t(1));
        QCOMPARE(fields[0].values, expected[0].values);
    }

    void saveRejectsOutOfGridInitialOverrideWithoutReplacingFile() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
        const QString path = dir_.filePath("invalid-node.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        const QByteArray original = readAll(path);
        QVERIFY(pm.initialConditionData().setNodeHead(8, 23.0));
        const auto saved = Module::saveProjectFile(path, {});
        QCOMPARE(saved.error, SaveErr::WriteFailed);
        QVERIFY(saved.detail.contains("node", Qt::CaseInsensitive));
        QCOMPARE(readAll(path), original);
        QVERIFY(pm.isDirty());
    }

    void manualCellPropertiesSurviveSaveAndLoad() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        CellEdit::setProperty(pm, 1, Model::HydroProperty::Kx, 0.012345);
        const QString path = dir_.filePath("cell-properties.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(path).ok());
        QCOMPARE(pm.getCellProperty(1, Model::HydroProperty::Kx), 0.012345);
    }

    void randomCellOverrideMetadataSurvivesSaveAndLoad() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
        auto properties = pm.getCellProperties(0);
        properties.setRandom(Model::HydroProperty::Kx, 0.2, 0.7, 421, Model::CovarianceType::Gaussian,
                             2.0, 3.0, 4.0);
        CellEdit::setProperties(pm, 0, properties);
        const QString path = dir_.filePath("random-cell.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(path).ok());
        const auto restored = pm.getCellProperties(0)[Model::HydroProperty::Kx];
        QVERIFY(restored.isRandom);
        QCOMPARE(restored.mean, 0.2);
        QCOMPARE(restored.variance, 0.7);
        QCOMPARE(restored.seed, 421u);
        QVERIFY(restored.covarianceType == Model::CovarianceType::Gaussian);
        QCOMPARE(restored.correlationScaleX, 2.0);
        QCOMPARE(restored.correlationScaleY, 3.0);
        QCOMPARE(restored.correlationScaleZ, 4.0);
        QVERIFY(restored.property == Model::HydroProperty::Kx);
    }

    void truncatedCellOverridesDoNotReplaceOpenProject() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 0.25);
        auto bytes = savedBytes(false);
        QVERIFY(!bytes.isEmpty());
        bytes.chop(1);
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 0.75);
        QCOMPARE(loadBytes(bytes).error, Err::BadBody);
        QCOMPARE(pm.getCellProperty(0, Model::HydroProperty::Kx), 0.75);
    }

    void initTestCase() {
        // Real project content for the saves below.
        QVERIFY(Module::loadProjectFile(example("test1.vsp")).ok());
    }

    void roundTrip_data() {
        QTest::addColumn<QString>("example");
        QTest::newRow("test1") << "test1.vsp";
        QTest::newRow("test2") << "test2.vsp";
    }

    void roundTrip() {
        QFETCH(QString, example);
        const QString src = TstVspRoundTrip::example(example);
        const QByteArray original = readAll(src);
        QVERIFY2(!original.isEmpty(), qPrintable("cannot read " + src));

        const auto loaded = Module::loadProjectFile(src);
        QCOMPARE(loaded.error, Err::None);
        QVERIFY2(!loaded.viewBlock.isEmpty(), "example has a view block");

        // save -> load -> save: the view block survives and the file has the original size.
        // Bytes may differ from the original: the cell->material map is an unordered_map.
        auto cycle = [&](const QString& name, const QByteArray& view) {
            const QString path = dir_.filePath(name);
            const auto saved = Module::saveProjectFile(path, view);
            [&] { QVERIFY2(saved.ok(), qPrintable(saved.detail)); }();
            const auto reloaded = Module::loadProjectFile(path);
            [&] { QCOMPARE(reloaded.error, Err::None); }();
            [&] { QCOMPARE(reloaded.viewBlock, view); }();
            return readAll(path);
        };
        const QByteArray saved1 = cycle("s1.vsp", loaded.viewBlock);
        QCOMPARE(saved1.size(), original.size());
        const QByteArray saved2 = cycle("s2.vsp", loaded.viewBlock);
        const QByteArray saved3 = cycle("s3.vsp", loaded.viewBlock);
        QCOMPARE(saved2.size(), saved1.size());
        // MSVC's unordered_map reverses order on each reload, so the stable
        // property is period 2: save N+2 == save N.
        QVERIFY2(saved3 == saved1, "save/load/save/load/save drifts");
    }

    void saveWithoutViewBlockLoadsWithoutOne() {
        const QString path = dir_.filePath("noview.vsp");
        QVERIFY(Module::saveProjectFile(path, QByteArray()).ok());
        const auto r = Module::loadProjectFile(path);
        QCOMPARE(r.error, Err::None);
        QVERIFY(r.viewBlock.isEmpty());
    }

    void randomMaterialSamplesSurviveRefinedGridRoundTrip() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(4, 1, 1, 1.0, 1.0, 1.0));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        QVERIFY(pm.updateMaterial(id, material));
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3}, id));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 3, 2));
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(2e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        QVERIFY(pm.updateMaterial(id, material));
        const double beforeSpacing = pm.getCellProperty(0, Model::HydroProperty::Kx);
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0, 1.0, 1.0}));
        const double afterSpacing = pm.getCellProperty(0, Model::HydroProperty::Kx);
        QVERIFY(beforeSpacing != afterSpacing);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(pm.getCellProperty(0, Model::HydroProperty::Kx), beforeSpacing);
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(pm.getCellProperty(0, Model::HydroProperty::Kx), afterSpacing);
        std::vector<double> samples;
        for (int cell = 0; cell < 8; ++cell) {
            samples.push_back(pm.getCellProperty(cell, Model::HydroProperty::Kx));
        }
        QCOMPARE(samples[0], samples[1]);
        QVERIFY(samples[0] != samples[2]);
        const QString path = dir_.filePath("random-refined.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(path).ok());
        for (int cell = 0; cell < 8; ++cell) {
            QCOMPARE(pm.getCellProperty(cell, Model::HydroProperty::Kx), samples[cell]);
        }
    }

    void unevenGridSamplesFollowMaterialAndGridHistoryThroughReopen() {
        auto& pm = Module::ProjectManager::instance();
        using Model::HydroProperty;
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(HydroProperty::Kx,
            Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               HydroProperty::Kx));
        QVERIFY(pm.updateMaterial(id, material));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QVERIFY(GridAxisEdit::refine(pm, 'Y', 1, 1, 3));
        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 4));
        QVERIFY(pm.materialData().setCachedRandomFields({
            {id, HydroProperty::Kx, {0.0, std::log(2.0), std::log(3.0), std::log(4.0),
                                    std::log(5.0), std::log(6.0), std::log(7.0), std::log(8.0)}}}));
        const auto kx = [&](long cell) { return pm.getCellProperty(cell, HydroProperty::Kx); };
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 11, 47, 48, 59}, id));
        QCOMPARE(kx(0), 1.0);
        QCOMPARE(kx(1), 1.0);
        QCOMPARE(kx(2), 2.0);
        QCOMPARE(kx(11), 4.0);
        QCOMPARE(kx(47), 4.0);
        QCOMPARE(kx(48), 5.0);
        QCOMPARE(kx(59), 8.0);
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(kx(47), 4.0);
        QCOMPARE(kx(59), 8.0);

        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 3));
        QCOMPARE(kx(63), 4.0);
        QCOMPARE(kx(79), 8.0);
        CellEdit::setProperty(pm, 79, HydroProperty::Kx, 42.0);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(kx(47), 4.0);
        QCOMPARE(kx(59), 42.0);
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(kx(63), 4.0);
        QCOMPARE(kx(79), 42.0);

        const QString path = dir_.filePath("uneven-grid-samples.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(path).ok());
        QCOMPARE(kx(3), 2.0);
        QCOMPARE(kx(63), 4.0);
        QCOMPARE(kx(64), 5.0);
        QCOMPARE(kx(79), 42.0);
    }

    void failedSaveLeavesPreviousFileIntact() {
        const QString path = dir_.filePath("keep.vsp");
        QVERIFY(Module::saveProjectFile(path, "OLD").ok());
        const QByteArray before = readAll(path);

        // A read-only target cannot be replaced: the commit fails.
        QFile f(path);
        QVERIFY(f.setPermissions(QFileDevice::ReadOwner));
        const auto r = Module::saveProjectFile(path, "NEWER VIEW BLOCK");
        f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);

        QVERIFY(!r.ok());
        QVERIFY(r.error == SaveErr::CommitFailed || r.error == SaveErr::CannotOpen);
        QCOMPARE(readAll(path), before);
        QCOMPARE(Module::loadProjectFile(path).viewBlock, QByteArray("OLD"));
    }

    void saveIntoMissingFolderFails() {
        const auto r = Module::saveProjectFile(dir_.filePath("no/such/dir/x.vsp"), QByteArray());
        QCOMPARE(r.error, SaveErr::CannotOpen);
        QVERIFY(!r.detail.isEmpty());
    }

    void errors() {
        const QByteArray good = savedBytes(true);
        QVERIFY(!good.isEmpty());
        constexpr quint32 magic = Module::kProjectMagic;
        constexpr quint16 version = Module::kProjectVersion;
        quint64 off = 0;
        { QDataStream ds(good); quint32 m; quint16 v; ds >> m >> v >> off; }

        QCOMPARE(Module::loadProjectFile(dir_.filePath("missing.vsp")).error, Err::CannotOpen);
        QCOMPARE(loadBytes(QByteArray("VS")).error, Err::BadMagic); // too short to hold the magic

        QByteArray badMagic = good;
        badMagic[0] = 'X';
        QCOMPARE(loadBytes(badMagic).error, Err::BadMagic);

        QCOMPARE(loadBytes(withHeader(good, magic, version - 1, off)).error, Err::OldVersion);
        QCOMPARE(loadBytes(withHeader(good, magic, version, 5)).error, Err::BadOffset);
        QCOMPARE(loadBytes(good.left(good.size() / 2)).error, Err::Truncated);

        // Body cut short but offset still inside the file: the body read must fail.
        const int hdr = Module::kProjectHeaderBytes;
        QCOMPARE(loadBytes(withHeader(good.left(hdr + 3), magic, version, hdr + 3)).error, Err::BadBody);
    }

    void offsetAtEndOfFileMeansNoViewBlock() {
        const QByteArray noView = savedBytes(false);
        const auto r = loadBytes(withHeader(noView, Module::kProjectMagic, Module::kProjectVersion, noView.size()));
        QCOMPARE(r.error, Err::None);
        QVERIFY(r.viewBlock.isEmpty());
    }

    void oversizedViewBlockIsRejectedBeforeReplacingProject() {
        auto& pm = Module::ProjectManager::instance();
        const QByteArray good = savedBytes(false);
        const QString path = dir_.filePath("oversized-view.vsp");
        QFile file(path);
        QVERIFY(file.open(QFile::WriteOnly | QFile::Truncate));
        const QByteArray header = withHeader(good, Module::kProjectMagic, Module::kProjectVersion, good.size());
        QCOMPARE(file.write(header), qint64(header.size()));
        QVERIFY(file.resize(good.size() + 16 * 1024 * 1024 + 1));
        file.close();
        const int materialCount = pm.materialData().materialCount();
        QCOMPARE(Module::loadProjectFile(path).error, Err::BadBody);
        QCOMPARE(pm.materialData().materialCount(), materialCount);
        QCOMPARE(Module::saveProjectFile(path, QByteArray(16 * 1024 * 1024 + 1, 'x')).error,
                 SaveErr::BadViewBlock);
    }

    void shortFiles_badMagicUnlessMagicIsValid() {
        QCOMPARE(loadBytes(QByteArray()).error, Err::BadMagic);
        QCOMPARE(loadBytes(QByteArray("VS")).error, Err::BadMagic);
        QCOMPARE(loadBytes(QByteArray("VSAF")).error, Err::BadMagic); // 4 bytes, wrong magic

        QByteArray magicOnly;
        QDataStream ds(&magicOnly, QIODevice::WriteOnly);
        ds << Module::kProjectMagic;
        QCOMPARE(loadBytes(magicOnly).error, Err::Truncated); // valid magic, no header
    }

    void failedLoad_leavesOpenProjectUntouched() {
        auto& pm = Module::ProjectManager::instance();
        const QByteArray good = savedBytes(false);
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        pm.markDirty();
        QCOMPARE(pm.undoStack()->count(), 1);
        QVERIFY(pm.isDirty());

        const int hdr = Module::kProjectHeaderBytes;
        const auto r = loadBytes(withHeader(good.left(hdr + 3), Module::kProjectMagic, Module::kProjectVersion, hdr + 3));
        QCOMPARE(r.error, Err::BadBody);
        QCOMPARE(pm.gridData().nx(), 2); // nothing was replaced, so history and dirty state stay valid
        QCOMPARE(pm.undoStack()->count(), 1);
        QVERIFY(pm.isDirty());
    }

    // A truncated body leaves the open project and its undo history untouched.
    void failureWhileApplyingLoad_restoresOpenProject() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        const QByteArray other = savedBytes(false);
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        QCOMPARE(pm.undoStack()->count(), 1);
        QVERIFY(pm.isDirty());
        vtkSmartPointer<vtkUnstructuredGrid> displayedMesh = pm.gridData().grid();

        const auto r = loadBytes(other.left(other.size() / 2));
        QCOMPARE(r.error, Err::BadBody);
        QCOMPARE(pm.gridData().nx(), 2);
        QCOMPARE(pm.gridData().ny(), 2);
        QCOMPARE(pm.gridData().grid(), displayedMesh.GetPointer());
        QCOMPARE(pm.undoStack()->count(), 1);
        QCOMPARE(pm.undoStack()->index(), 1);
        QVERIFY(pm.isDirty());
        QVERIFY(pm.undoStack()->undo());
    }

    void failureWhileApplyingLoad_leavesListsUntouched() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
        const QByteArray other = savedBytes(false);
        pm.addMaterial(Model::MaterialDefinition(0, "Restored material"));
        pm.addBC(Model::BoundaryCondition("Restored BC", Model::BCType::Head));
        int visibleMaterials = -1;
        int visibleBCs = -1;
        const auto materialConnection = connect(&pm.materialData(), &Model::MaterialData::materialsChanged, this, [&] {
            visibleMaterials = static_cast<int>(pm.materialData().getAllMaterials().size());
        });
        const auto bcConnection = connect(&pm.bcData(), &Model::BoundaryConditionData::bcsChanged, this, [&] {
            visibleBCs = static_cast<int>(pm.bcData().getAllBCs().size());
        });
        const auto result = loadBytes(other.left(other.size() / 2));
        disconnect(materialConnection);
        disconnect(bcConnection);
        QCOMPARE(result.error, Err::BadBody);
        QCOMPARE(visibleMaterials, -1);
        QCOMPARE(visibleBCs, -1);
    }

    void notificationException_keepsLoadCommittedAndTracksLaterEdits() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        const QByteArray other = savedBytes(false);
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        const auto failing = connect(&pm.materialData(), &Model::MaterialData::materialsChanged,
                                     this, [] { throw std::bad_alloc(); });
        const auto failingUndo = connect(pm.undoStack(), &QUndoStack::indexChanged,
                                         this, [] { throw std::bad_alloc(); });
        QSignalSpy canUndoChanged(pm.undoStack(), &QUndoStack::canUndoChanged);
        QSignalSpy replaced(&pm, &Module::ProjectManager::projectReplaced);

        const auto result = loadBytes(other);
        disconnect(failing);
        disconnect(failingUndo);
        QCOMPARE(result.error, Err::None);
        QCOMPARE(pm.gridData().nx(), 3);
        QCOMPARE(pm.undoStack()->count(), 0);
        QCOMPARE(canUndoChanged.count(), 1);
        QCOMPARE(replaced.count(), 1);
        QVERIFY(!pm.isDirty());
        QVERIFY(pm.initialConditionData().setUniformHead(42.0));
        QVERIFY(pm.isDirty());
    }

    // The file does not hold per-cell property values: the rollback must still give back the open project's own.
    // Adding and removing materials and BCs are undoable edits, so the rollback is checked by undoing each step explicitly.
    void failureWhileApplyingLoad_preservesIdsNeededByUndo() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
        const QByteArray other = savedBytes(false);

        const int deletedMaterial = pm.addMaterial(Model::MaterialDefinition(0, "Deleted material"));
        const int deletedBC = pm.addBC(Model::BoundaryCondition("Deleted BC", Model::BCType::Head));
        QVERIFY(pm.removeMaterial(deletedMaterial));
        QVERIFY(pm.removeBC(deletedBC));

        const auto result = loadBytes(other.left(other.size() / 2));
        QCOMPARE(result.error, Err::BadBody);

        const int newMaterial = pm.addMaterial(Model::MaterialDefinition(0, "New material"));
        const int newBC = pm.addBC(Model::BoundaryCondition("New BC", Model::BCType::Head));
        QCOMPARE(newMaterial, deletedMaterial + 1);
        QCOMPARE(newBC, deletedBC + 1);
        QVERIFY(pm.undoStack()->undo()); // the new BC, now on the stack
        QVERIFY(pm.undoStack()->undo()); // the new material
        QVERIFY(pm.undoStack()->undo()); // the BC removal
        QVERIFY(pm.undoStack()->undo()); // the material removal
        QVERIFY(pm.materialData().getMaterial(deletedMaterial));
        QVERIFY(pm.bcData().getBC(deletedBC));
        QVERIFY(!pm.materialData().getMaterial(newMaterial));
        QVERIFY(!pm.bcData().getBC(newBC));
    }

    void failureWhileApplyingLoad_keepsCellPropertyValues() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        const QByteArray other = savedBytes(false);
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));
        CellEdit::setProperty(pm, 1, Model::HydroProperty::Kx, 12345.0);

        const auto r = loadBytes(other.left(other.size() / 2));
        QCOMPARE(r.error, Err::BadBody);
        QCOMPARE(pm.getCellProperty(1, Model::HydroProperty::Kx), 12345.0);
    }

    void offsetAtTheSettingsBlock_failsAndLeavesOpenProjectUntouched() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));
        { auto s = pm.modelSettings(); s.setTitle("MARKER"); pm.updateModelSettings(s); }
        const QByteArray good = savedBytes(true);

        // The settings block ends the body and starts with the title: a QString is a quint32 byte count
        // then UTF-16BE, so the block begins four bytes before the marker's characters.
        const QString marker = "MARKER";
        QByteArray utf16;
        for (const QChar c : marker) { utf16.append(char(c.unicode() >> 8)); utf16.append(char(c.unicode() & 0xFF)); }
        const qsizetype settingsStart = good.indexOf(utf16) - 4;
        QVERIFY(settingsStart > Module::kProjectHeaderBytes);

        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        { auto s = pm.modelSettings(); s.setTitle("open project"); pm.updateModelSettings(s); }
        const auto r = loadBytes(withHeader(good, Module::kProjectMagic, Module::kProjectVersion, settingsStart));
        QCOMPARE(r.error, Err::BadBody);
        QCOMPARE(pm.gridData().nx(), 3);
        QCOMPARE(pm.modelSettings().title(), QString("open project"));
    }

    // A valid header over a grid body that GridData rejects (zero dimension, negative spacing count) is a bad
    // file, not an exception, and the open project stays as it was.
    void invalidGridBody_isBadBodyNotAnException_data() {
        QTest::addColumn<qint32>("nx");
        QTest::addColumn<qint32>("xsSize");
        QTest::newRow("zero dimension") << qint32(0) << qint32(0);
        QTest::newRow("negative dimension") << qint32(-2) << qint32(0);
        QTest::newRow("negative spacing count") << qint32(1) << qint32(-1);
        QTest::newRow("spacing count != dimension") << qint32(2) << qint32(1);
    }

    void invalidGridBody_isBadBodyNotAnException() {
        QFETCH(qint32, nx);
        QFETCH(qint32, xsSize);
        QByteArray body;
        {
            QDataStream b(&body, QIODevice::WriteOnly);
            b << quint8(1) << nx << qint32(1) << qint32(1) << 0.0 << 0.0 << 0.0;
            b << xsSize;
            for (qint32 i = 0; i < xsSize; ++i) b << 1.0;
            b << qint32(1) << 1.0 << qint32(1) << 1.0;  // y, z spacings
            b << qint32(0) << qint32(0) << qint32(0);   // refinement flags
        }
        QByteArray file;
        {
            QDataStream h(&file, QIODevice::WriteOnly);
            h << Module::kProjectMagic << Module::kProjectVersion << quint64(0);
        }
        file += body;

        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        Module::ProjectLoadResult r;
        try {
            r = loadBytes(file);
        } catch (const std::exception& e) {
            QFAIL(e.what());
        }
        QCOMPARE(r.error, Err::BadBody);
        QCOMPARE(pm.gridData().nx(), 3);
    }

    void collapsedGridAxisLeavesOpenProjectUntouched() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        QByteArray bytes = savedBytes(false);
        QDataStream stream(&bytes, QIODevice::ReadWrite);
        // Skip the header, grid flag, dimensions, origin and X spacing count.
        QVERIFY(stream.device()->seek(Module::kProjectHeaderBytes + 1 + 3 * 4 + 3 * 8 + 4));
        stream << 1e16 << 1.0;

        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 3.0}));
        const auto* mesh = pm.gridData().grid();
        QCOMPARE(loadBytes(bytes).error, Err::BadBody);
        QCOMPARE(pm.gridData().grid(), mesh);
        QCOMPARE(pm.gridData().xSpacing(), (std::vector<double>{2.0, 3.0}));
        QCOMPARE(pm.undoStack()->count(), 1);
        QVERIFY(pm.isDirty());
    }

    void refinedGridLoadUsesCellLimit_data() {
        QTest::addColumn<qint32>("layers");
        QTest::addColumn<bool>("accepted");
        QTest::newRow("legacy grid above point limit") << qint32(25000) << true;
        QTest::newRow("grid exceeds representable node count") << qint32(200001) << false;
    }

    void refinedGridLoadUsesCellLimit() {
        QFETCH(qint32, layers);
        QFETCH(bool, accepted);
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const auto empty = savedBytes(false);
        QByteArray bytes;
        QDataStream stream(&bytes, QIODevice::WriteOnly);
        // Each base layer splits into 10 cells. Both cases exceed one million points.
        stream << Module::kProjectMagic << Module::kProjectVersion << quint64(0);
        stream << quint8(1) << layers << qint32(1) << qint32(1) << 0.0 << 0.0 << 0.0;
        stream << layers;
        for (qint32 i = 0; i < layers; ++i) stream << 1.0;
        stream << qint32(1) << 1.0 << qint32(1) << 1.0;
        stream << layers;
        for (qint32 i = 0; i < layers; ++i) stream << quint8(10);
        if (accepted) {
            stream << qint32(0) << qint32(0);
        } else {
            stream << qint32(1) << quint8(255) << qint32(1) << quint8(255);
        }
        stream << qint32(0); // cell materials
        bytes += empty.mid(Module::kProjectHeaderBytes + 1); // remaining project sections

        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        pm.markClean();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 3.0}));
        const auto* mesh = pm.gridData().grid();
        const auto result = loadBytes(bytes);
        if (accepted) {
            QCOMPARE(result.error, Err::None);
            QCOMPARE(pm.gridData().getTotalCellsWithRefinement(), 250000);
            return;
        }
        QCOMPARE(result.error, Err::BadBody);
        QCOMPARE(pm.gridData().grid(), mesh);
        QCOMPARE(pm.undoStack()->count(), 1);
        QVERIFY(pm.isDirty());
    }

    void legacyRefinedGridOverOneMillionCells() {
        if (!qEnvironmentVariableIsSet("VSAFT_TEST_LARGE_GRID")) QSKIP("Set VSAFT_TEST_LARGE_GRID for the large load test");
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const auto empty = savedBytes(false);
        QByteArray bytes;
        QDataStream stream(&bytes, QIODevice::WriteOnly);
        stream << Module::kProjectMagic << Module::kProjectVersion << quint64(0);
        stream << quint8(1) << qint32(100) << qint32(100) << qint32(51) << 0.0 << 0.0 << 0.0;
        for (int count : {100, 100, 51}) {
            stream << qint32(count);
            for (int index = 0; index < count; ++index) stream << 1.0;
        }
        stream << qint32(0) << qint32(0) << qint32(51);
        for (int index = 0; index < 51; ++index) stream << quint8(index < 50 ? 2 : 1);
        stream << qint32(0);
        bytes += empty.mid(Module::kProjectHeaderBytes + 1);
        QCOMPARE(loadBytes(bytes).error, Err::None);
        QCOMPARE(pm.gridData().getTotalCellsWithRefinement(), 1010000);
        pm.newProject();
    }

    void legacyRefinedGridOverTwoMillionCells() {
        if (!qEnvironmentVariableIsSet("VSAFT_TEST_LARGE_GRID")) QSKIP("Set VSAFT_TEST_LARGE_GRID for the large load test");
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const auto empty = savedBytes(false);
        QByteArray bytes;
        QDataStream stream(&bytes, QIODevice::WriteOnly);
        stream << Module::kProjectMagic << Module::kProjectVersion << quint64(0);
        stream << quint8(1) << qint32(1) << qint32(1) << qint32(1) << 0.0 << 0.0 << 0.0;
        for (int axis = 0; axis < 3; ++axis) stream << qint32(1) << 1.0;
        stream << qint32(1) << quint8(125) << qint32(1) << quint8(127) << qint32(1) << quint8(126);
        stream << qint32(0);
        bytes += empty.mid(Module::kProjectHeaderBytes + 1);
        QCOMPARE(loadBytes(bytes).error, Err::None);
        QCOMPARE(pm.gridData().getTotalCellsWithRefinement(), 2000250);
        pm.newProject();
    }

    void inverseObservationUsesSolverLayoutAndRefinedNodeAfterReload() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        Model::WellDefinition well;
        well.setName("Observation");
        well.setX(1.0);
        well.setY(1.0);
        well.setZ(1.0);
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        Model::WellStressAssignment observation;
        observation.setActive(true);
        observation.setMonitoring(true);
        observation.setMeasuredHeads({{1.0, 10.0}});
        observation.setMeasuredFluxX({{1.0, 2.0}});
        observation.setMeasuredFluxY({{1.0, 3.0}});
        observation.setMeasuredMoisture({{1.0, 0.5}});
        pm.assignWellToStress(pm.stressData().getCurrentStressId(), wellId, observation);
        auto settings = pm.modelSettings();
        settings.setModelType(Model::ModelSettings::ModelType::Inverse);
        pm.updateModelSettings(settings);

        QVERIFY(loadBytes(savedBytes(false)).ok());
        std::string error;
        QVERIFY2(pm.exportSimulationFiles(dir_.path().toStdString(), error), error.c_str());
        const auto nodes = readAll(dir_.filePath("node.dat")).trimmed().split('\n');
        QCOMPARE(nodes.size(), 36);
        QCOMPARE(nodes[18].simplified(), QByteArray("19 1 1 1 100 0 0"));
        const auto observations = readAll(dir_.filePath("InvObs.dat")).trimmed().split('\n');
        QCOMPARE(observations.size(), 2);
        QCOMPARE(observations[0].simplified(), QByteArray("1 1"));
        QCOMPARE(observations[1].simplified(), QByteArray("19 \"Observation\" 1 10 2 3 0.5"));
    }

    void invalidWellSeriesSavePreservesExistingFile_data() {
        QTest::addColumn<bool>("injectionWithoutPumping");
        QTest::newRow("negative-time") << false;
        QTest::newRow("injection-without-pumping") << true;
    }

    void invalidWellSeriesSavePreservesExistingFile() {
        QFETCH(bool, injectionWithoutPumping);
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        auto* stress = pm.stressData().getStress(pm.stressData().getCurrentStressId());
        stress->name = "Test Stress";
        const QByteArray good = savedBytes(false);
        QVERIFY(!good.isEmpty());
        Model::WellStressAssignment bad;
        bad.setWellId(wellId);
        bad.setMonitoring(true);
        if (injectionWithoutPumping) bad.setInjectionConcentrations({{0.0, 1.0}});
        else bad.setMeasuredHeads({{-1.0, 10.0}});
        stress->wellAssignments[wellId] = bad;
        pm.markDirty();

        const QString path = dir_.filePath("good.vsp");
        const auto r = Module::saveProjectFile(path, {});
        QCOMPARE(r.error, SaveErr::WriteFailed);
        QVERIFY2(r.detail.contains("Observation"), qPrintable(r.detail));
        QVERIFY2(r.detail.contains("Test Stress"), qPrintable(r.detail));
        QVERIFY2(r.detail.contains(injectionWithoutPumping ? "pumping" : "Measured Head"), qPrintable(r.detail));
        QCOMPARE(readAll(path), good);
        QVERIFY(pm.isDirty());
    }

    void decodeAcceptsSavedBodyAndRejectsNoDevice() {
        Module::ProjectManager::instance().newProject();
        const QByteArray bytes = savedBytes(false);
        QDataStream valid(bytes.mid(Module::kProjectHeaderBytes));
        QVERIFY(Module::decodeProject(valid));

        QDataStream noDevice;
        QVERIFY(!Module::decodeProject(noDevice));
    }

    // Earlier builds loaded any series, so a file can hold rows the rule now forbids (here a negative time). The load
    // keeps the project and the good rows, and the notice names the well and series that lost rows.
    void badWellSeriesRowsAreDroppedOnLoadWithWellAndSeriesNamed() {
        QByteArray bytes;
        headSeriesFile(timeValueRecord(-1.0, 10.0) + timeValueRecord(2.0, 20.0), bytes);
        QVERIFY(!bytes.isEmpty());
        auto& pm = Module::ProjectManager::instance();
        const auto r = loadBytes(bytes);
        QCOMPARE(r.error, Err::None);
        QCOMPARE(r.repairs.size(), size_t{1});
        QVERIFY(r.repairs.front().text().contains("Observation"));
        QVERIFY(r.repairs.front().text().contains("Measured Head"));
        const auto* stress = pm.stressData().getStress(pm.stressData().getCurrentStressId());
        QVERIFY(stress);
        const auto& heads = stress->wellAssignments.begin()->second.measuredHeads();
        QCOMPARE(heads.size(), size_t(1));
        QCOMPARE(heads[0].time, 2.0);
        QVERIFY(pm.isDirty());  // the file on disk still has the dropped row
        pm.newProject();
    }

    void repairedProjectIsPublishedDirty() {
        QByteArray bytes;
        headSeriesFile(timeValueRecord(-1.0, 10.0) + timeValueRecord(2.0, 20.0), bytes);
        QVERIFY(!bytes.isEmpty());
        auto& pm = Module::ProjectManager::instance();
        QList<bool> dirtyAtReplacement;
        QObject observer;
        connect(&pm, &Module::ProjectManager::projectReplaced, &observer,
                [&] { dirtyAtReplacement.append(pm.isDirty()); });
        QSignalSpy dirtyChanged(&pm, &Module::ProjectManager::dirtyChanged);

        QVERIFY(loadBytes(bytes).ok());
        QCOMPARE(dirtyAtReplacement, QList<bool>{true});
        QCOMPARE(dirtyChanged.size(), 1);
        QCOMPARE(dirtyChanged.at(0).at(0).toBool(), true);

        dirtyChanged.clear();
        dirtyAtReplacement.clear();
        QVERIFY(loadBytes(bytes).ok());
        QCOMPARE(dirtyAtReplacement, QList<bool>{true});
        QVERIFY(dirtyChanged.isEmpty());
        pm.newProject();
    }

    void stressCanBeRenamedAfterRepairRemovesItsLastPumpingRow() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::WellDefinition well;
        well.setName("Repair well");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        const int stressId = pm.stressData().getCurrentStressId();
        auto& assignment = pm.stressData().getStress(stressId)->wellAssignments[wellId];
        assignment.setWellId(wellId);
        assignment.setPumpingRates({{123.0, -456.0}});
        assignment.setMeasuredHeads({{0.0, 10.0}});
        auto bytes = savedBytes(false);
        const auto validRow = timeValueRecord(123.0, -456.0);
        QCOMPARE(bytes.count(validRow), 1);
        bytes.replace(validRow, timeValueRecord(-123.0, -456.0));
        QVERIFY(loadBytes(bytes).ok());

        auto edited = *pm.stressData().getStress(stressId);
        edited.name = "Renamed stress";
        std::string reason;
        QVERIFY2(pm.updateStress(stressId, edited, &reason), reason.c_str());
        const auto* renamed = pm.stressData().getStress(stressId);
        QCOMPARE(renamed->name, std::string("Renamed stress"));
        const auto& saved = renamed->wellAssignments.at(wellId);
        QCOMPARE(saved.measuredHeads().front().value, 10.0);
        QVERIFY(!saved.hasFunction());

        edited.wellAssignments.at(wellId).setMeasuredHeads({{0.0, 20.0}});
        QVERIFY(!pm.updateStress(stressId, edited));
        pm.newProject();
    }

    // The 16 bytes of one saved time-value record.
private:
    static QByteArray timeValueRecord(double t, double v) {
        QByteArray b;
        QDataStream ds(&b, QIODevice::WriteOnly);
        ds << t << v;
        return b;
    }

    // Saves a monitoring well and replaces its two contiguous measured-head records in the saved bytes.
    void headSeriesFile(const QByteArray& replacement, QByteArray& result) {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        Model::WellStressAssignment watch;
        watch.setWellId(wellId);
        watch.setMonitoring(true);
        watch.setMeasuredHeads({{1.0, 10.0}, {2.0, 20.0}});
        pm.stressData().getStress(pm.stressData().getCurrentStressId())->wellAssignments[wellId] = watch;
        QByteArray bytes = savedBytes(false);
        const QByteArray inOrder = timeValueRecord(1.0, 10.0) + timeValueRecord(2.0, 20.0);
        QCOMPARE(bytes.count(inOrder), 1);
        bytes.replace(inOrder, replacement);
        pm.newProject();
        result = std::move(bytes);
    }

private slots:
    // Rule: times are sorted. Out-of-order rows lose nothing, so they load sorted without a notice.
    void wellSeriesOutOfOrderLoadsSorted() {
        QByteArray bytes;
        headSeriesFile(timeValueRecord(2.0, 20.0) + timeValueRecord(1.0, 10.0), bytes);
        QVERIFY(!bytes.isEmpty());
        const auto r = loadBytes(bytes);
        QCOMPARE(r.error, Err::None);
        QVERIFY(r.repairs.empty());
        auto& pm = Module::ProjectManager::instance();
        const auto* stress = pm.stressData().getStress(pm.stressData().getCurrentStressId());
        QVERIFY(stress);
        const auto& heads = stress->wellAssignments.begin()->second.measuredHeads();
        QCOMPARE(heads.size(), size_t(2));
        QCOMPARE(heads[0].time, 1.0);
        pm.newProject();
    }

    // A NaN time is dropped before any sort (a NaN breaks the ordering std::sort relies on).
    void wellSeriesNaNTimeRowIsDroppedOnLoad() {
        QByteArray bytes;
        headSeriesFile(timeValueRecord(qQNaN(), 10.0) + timeValueRecord(2.0, 20.0), bytes);
        QVERIFY(!bytes.isEmpty());
        const auto r = loadBytes(bytes);
        QCOMPARE(r.error, Err::None);
        QCOMPARE(r.repairs.size(), size_t{1});
        QVERIFY(r.repairs.front().text().contains("Measured Head"));
        Module::ProjectManager::instance().newProject();
    }

    // Rule: injection concentration needs pumping. updateStress refuses to save such a stress, so a loaded one could
    // never be edited again. Earlier builds could write one (removing the last pumping row kept the injection data),
    // so the load keeps the well and drops the orphaned injection series instead of refusing the whole project.
    void injectionWithoutPumpingIsDroppedOnLoad() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        Model::WellStressAssignment bad;
        bad.setWellId(wellId);
        bad.setMonitoring(true);
        bad.setPumpingRates({{17.0, 123.0}});
        bad.setInjectionConcentrations({{0.0, 1.0}});
        pm.stressData().getStress(pm.stressData().getCurrentStressId())->wellAssignments[wellId] = bad;
        QByteArray bytes = savedBytes(false);
        QByteArray pumping;
        QDataStream(&pumping, QIODevice::WriteOnly) << qint32(1) << 17.0 << 123.0;
        QCOMPARE(bytes.count(pumping), 1);
        bytes.replace(pumping, QByteArray(4, '\0'));
        pm.newProject();
        const auto r = loadBytes(bytes);
        QCOMPARE(r.error, Err::None);
        const auto* stress = pm.stressData().getStress(pm.stressData().getCurrentStressId());
        QVERIFY(stress);
        QCOMPARE(stress->wellAssignments.count(wellId), size_t(1));
        const auto& loaded = stress->wellAssignments.at(wellId);
        QVERIFY(!loaded.hasInjectionConcentration());
        QVERIFY(loaded.seriesProblem().empty());
        // The user is told what was dropped, and where.
        QCOMPARE(r.repairs.size(), size_t{1});
        QVERIFY(r.repairs.front().text().contains("Observation"));
        QVERIFY(r.repairs.front().text().contains("Injection Concentration"));
        QVERIFY(r.detail.isEmpty());
        // The file on disk still has the orphaned data, so the open project must count as changed.
        QVERIFY(pm.isDirty());
    }

    void refinedMaterialPropertiesRoundTrip_data() {
        QTest::addColumn<bool>("refined");
        QTest::newRow("base") << false;
        QTest::newRow("refined") << true;
    }

    void refinedMaterialPropertiesRoundTrip() {
        QFETCH(bool, refined);
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
        if (refined) QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        const int cell = refined ? 1 : 0;
        Model::MaterialDefinition material(0, "Custom");
        material.setProperty(Model::HydroProperty::Kx, 0.001);
        material.setProperty(Model::HydroProperty::Ky, 0.002);
        material.setProperty(Model::HydroProperty::Ss, 0.003);
        const int id = pm.addMaterial(material);
        QVERIFY(id > 0);
        QVERIFY(pm.assignMaterialToCells({cell}, id));
        const auto expected = pm.getCellProperties(cell);
        const QString path = dir_.filePath("refined-material.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        QVERIFY(Module::loadProjectFile(path).ok());
        QCOMPARE(pm.getCellProperty(cell, Model::HydroProperty::Kx), 0.001);
        QCOMPARE(pm.getCellProperty(cell, Model::HydroProperty::Ky), 0.002);
        QCOMPARE(pm.getCellProperty(cell, Model::HydroProperty::Ss), 0.003);
        for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i)
            QCOMPARE(pm.getCellProperty(cell, static_cast<Model::HydroProperty>(i)), expected.properties[i].mean);
        QVERIFY(!pm.isDirty());
    }

    void refinedNodeDataKeepsCoordinatesAndLastNode() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        constexpr long lastNode = 11; // 2 x 1 x 1 cells give 12 nodes.
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("Head", Model::BCType::Head));
        QCOMPARE(pm.assignBCToNodes(bc, {lastNode}), Module::BCEditResult::Changed);
        pm.initialConditionData().setNodeHead(1, 42.0);
        pm.initialConditionData().setNodeHead(lastNode, 36.0);
        const QString path = dir_.filePath("refined.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(path).ok());
        QCOMPARE(pm.gridData().grid()->GetNumberOfCells(), vtkIdType(2));
        QCOMPARE(pm.gridData().grid()->GetNumberOfPoints(), vtkIdType(12));
        QCOMPARE(pm.stressData().getCurrentStress()->nodeBCAssignments.at(lastNode), bc);
        QCOMPARE(pm.initialConditionData().getNodeHead(1), 42.0);
        QCOMPARE(pm.initialConditionData().getNodeHead(lastNode), 36.0);
        double point[3];
        pm.gridData().grid()->GetPoint(1, point);
        QCOMPARE(point[0], 0.5);
    }

    void initialConditions_roundTripAndNewProjectReload() {
        auto& pm = Module::ProjectManager::instance();
        QSignalSpy changes(&pm.initialConditionData(), &Model::InitialConditionData::initialConditionsChanged);
        setUpInitialConditions();
        const QString path = dir_.filePath("ic.vsp");
        QVERIFY(Module::saveProjectFile(path, QByteArray()).ok());
        QVERIFY(!pm.isDirty());

        pm.newProject(); // resets them...
        QCOMPARE(pm.initialConditionData().overrideCount(), size_t(0));
        QVERIFY(pm.initialConditionData().uniformHead() != 37.5);
        QCOMPARE(Module::loadProjectFile(path).error, Err::None); // ...and the file gives them back
        verifyInitialConditions();
        QVERIFY(!pm.isDirty());
        QVERIFY(!changes.isEmpty());

        // Stable across another save/load, and in a fixed byte order.
        const QString again = dir_.filePath("ic2.vsp");
        QVERIFY(Module::saveProjectFile(again, QByteArray()).ok());
        QCOMPARE(readAll(again), readAll(path));
    }

    // A BC assignment to a node the saved grid does not have (a damaged file) must not load: the overlay would
    // hand the id to VTK GetPoint. Same rule as the initial-condition ids.
    void bcAssignmentOutsideSavedGrid_isRejected_data() {
        QTest::addColumn<qint64>("nodeId");
        QTest::newRow("negative") << qint64(-1);
        QTest::newRow("one past the last node") << qint64(12); // 2x1x1 cells = 12 nodes
    }

    void bcAssignmentOutsideSavedGrid_isRejected() {
        QFETCH(qint64, nodeId);
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        auto* stress = pm.stressData().getCurrentStress();
        QVERIFY(stress);
        stress->nodeBCAssignments[static_cast<long>(nodeId)] = 1;
        const QString path = dir_.filePath("badbc.vsp");
        QVERIFY(Module::saveProjectFile(path, QByteArray()).ok());
        QCOMPARE(Module::loadProjectFile(path).error, Err::BadBody);

        stress->nodeBCAssignments.erase(static_cast<long>(nodeId));
        stress->nodeBCAssignments[11] = 1; // the last node still loads
        QVERIFY(Module::saveProjectFile(path, QByteArray()).ok());
        QCOMPARE(Module::loadProjectFile(path).error, Err::None);
    }

    // A series count far beyond the data must fail fast (it used to loop ~2^31 times), for flow and transport alike.
    void bcSeriesCountBeyondData_isRejectedQuickly_data() {
        QTest::addColumn<bool>("flow");
        QTest::newRow("flow") << true;
        QTest::newRow("transport") << false;
    }

    void bcSeriesCountBeyondData_isRejectedQuickly() {
        QFETCH(bool, flow);
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        Model::BoundaryCondition bc("h", Model::BCType::Head);
        auto& series = (flow ? bc.getFlowBC() : bc.getTransportBC()).values;
        series.clear(); // the marker must be the first entry, right after the count
        series[123456.5] = 7.25;
        pm.bcData().addBC(bc);
        QByteArray bytes = savedBytes(false);

        // Layout: ... qint32 count(1), double t, double v ... : patch the count that precedes the marker time.
        QByteArray marker;
        QDataStream(&marker, QIODevice::WriteOnly) << 123456.5;
        const qsizetype at = bytes.indexOf(marker);
        QVERIFY(at >= 4);
        QByteArray huge;
        QDataStream(&huge, QIODevice::WriteOnly) << qint32(0x7fffffff);
        bytes.replace(at - 4, 4, huge);

        QElapsedTimer timer;
        timer.start();
        QCOMPARE(loadBytes(bytes).error, Err::BadBody);
        QVERIFY2(timer.elapsed() < 2000, qPrintable(QString("took %1 ms").arg(timer.elapsed())));
    }

    // A material or output-time count far beyond the data must fail fast too, and leave the open project alone.
    void materialAndOutputTimeCountBeyondData_isRejectedQuickly_data() {
        QTest::addColumn<bool>("material");
        QTest::newRow("materials") << true;
        QTest::newRow("output times") << false;
    }

    void materialAndOutputTimeCountBeyondData_isRejectedQuickly() {
        QFETCH(bool, material);
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        pm.materialData().clearMaterials();
        pm.materialData().clearCellAssignments();
        pm.timeStepData().clearOutputTimes();
        pm.timeStepData().addOutputTime(123456.5);
        pm.addMaterial(Model::MaterialDefinition(0, "ZzMarkerMaterial"));
        QByteArray bytes = savedBytes(false);

        // Layout: material = qint32 count, qint32 id, QString name; output time = qint32 count, double t.
        QByteArray marker;
        qsizetype back;
        if (material) {
            QDataStream out(&marker, QIODevice::WriteOnly);
            out << QString("ZzMarkerMaterial");
            back = 8;
        } else {
            QDataStream(&marker, QIODevice::WriteOnly) << 123456.5;
            back = 4;
        }
        const qsizetype at = bytes.indexOf(marker);
        QVERIFY(at >= back);
        QByteArray huge;
        QDataStream(&huge, QIODevice::WriteOnly) << qint32(0x7fffffff);
        bytes.replace(at - back, 4, huge);

        QElapsedTimer timer;
        timer.start();
        QCOMPARE(loadBytes(bytes).error, Err::BadBody);
        QVERIFY2(timer.elapsed() < 2000, qPrintable(QString("took %1 ms").arg(timer.elapsed())));
    }

    void initialConditions_olderFileLoadsWithDefaults() {
        auto& pm = Module::ProjectManager::instance();
        // Written without the block: what every file saved before initial conditions were persisted looks like.
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        const QByteArray older = savedBytes(false);

        setUpInitialConditions();
        QCOMPARE(loadBytes(older).error, Err::None);
        QCOMPARE(pm.initialConditionData().overrideCount(), size_t(0));
        QCOMPARE(pm.initialConditionData().uniformHead(), Model::InitialConditionData().uniformHead());
        QCOMPARE(pm.initialConditionData().uniformConcentration(), Model::InitialConditionData().uniformConcentration());

        setUpInitialConditions();
        QVERIFY(Module::loadProjectFile(example("test1.vsp")).ok());
        QCOMPARE(pm.initialConditionData().overrideCount(), size_t(0));
    }

    void initialConditions_damagedBlockIsBadBodyAndLeavesOpenProjectUntouched() {
        auto& pm = Module::ProjectManager::instance();
        setUpInitialConditions();
        const QByteArray good = savedBytes(false);

        const auto openProject = [&pm] {
            pm.newProject();
            QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
            pm.initialConditionData().setUniformHead(5.0);
            pm.initialConditionData().setNodeHead(2, 6.0);
        };
        const auto untouched = [&pm] {
            QCOMPARE(pm.gridData().nx(), 3);
            QCOMPARE(pm.initialConditionData().uniformHead(), 5.0);
            QCOMPARE(pm.initialConditionData().overrideCount(), size_t(1));
            QCOMPARE(pm.initialConditionData().getNodeHead(2), 6.0);
        };

        // The block is 98 bytes: 24 of tag, uniform values and count, then 57 (node 3) and 17 (node 11).
        for (const int cut : {1, 12, 30, 60, 70, 80}) {
            openProject();
            QCOMPARE(loadBytes(good.left(good.size() - cut)).error, Err::BadBody);
            untouched();
        }

        // An id past the saved grid's last node (11) is not a valid file either.
        QByteArray idEleven;
        { QDataStream ds(&idEleven, QIODevice::WriteOnly); ds << qint64(11) << quint8(1); }
        const qsizetype at = good.lastIndexOf(idEleven);
        QVERIFY(at > 0);
        QByteArray outOfRange = good;
        outOfRange[at + 7] = 12;
        openProject();
        QCOMPARE(loadBytes(outOfRange).error, Err::BadBody);
        untouched();

        QByteArray badTag = good; // the block's tag, the first thing after the settings
        const qsizetype tagAt = good.lastIndexOf("ICND");
        QVERIFY(tagAt > 0);
        badTag[tagAt] = 'X';
        openProject();
        QCOMPARE(loadBytes(badTag).error, Err::BadBody);
        untouched();
    }

    // The reader must consume the whole bounded block: a count damaged to zero must not silently drop the entries.
    void initialConditions_countZeroWithLeftoverBytesIsBadBody() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        pm.initialConditionData().setNodeHead(3, 11.0); // one-entry block
        QByteArray bytes = savedBytes(false);
        const qsizetype tagAt = bytes.lastIndexOf("ICND");
        QVERIFY(tagAt > 0);
        const qsizetype countAt = tagAt + 4 + 8 + 8; // tag, uniform head, uniform concentration
        for (int i = 0; i < 4; ++i) bytes[countAt + i] = 0;

        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        pm.initialConditionData().setNodeHead(2, 6.0);
        QCOMPARE(loadBytes(bytes).error, Err::BadBody);
        QCOMPARE(pm.gridData().nx(), 3);
        QCOMPARE(pm.initialConditionData().overrideCount(), size_t(1));
        QCOMPARE(pm.initialConditionData().getNodeHead(2), 6.0);
    }

    // A damaged view offset that lands on the ICND section would end the body after the settings (default initial
    // conditions) and hand the section to the view parser: the load must fail instead.
    void viewOffsetAtInitialConditions_isBadBodyAndLeavesOpenProjectUntouched() {
        auto& pm = Module::ProjectManager::instance();
        setUpInitialConditions();
        const QByteArray good = savedBytes(false);
        const qsizetype tagAt = good.lastIndexOf("ICND");
        QVERIFY(tagAt > 0);

        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        pm.initialConditionData().setUniformHead(5.0);
        const auto r = loadBytes(withHeader(good, Module::kProjectMagic, Module::kProjectVersion, tagAt));
        QCOMPARE(r.error, Err::BadBody);
        QVERIFY(r.viewBlock.isEmpty());
        QCOMPARE(pm.gridData().nx(), 3);
        QCOMPARE(pm.initialConditionData().uniformHead(), 5.0);
    }

    void initialConditions_duplicateIdsAreBadBody() {
        auto& pm = Module::ProjectManager::instance();
        setUpInitialConditions(); // overrides on nodes 3 and 11
        QByteArray bytes = savedBytes(false);
        QByteArray idEleven;
        { QDataStream ds(&idEleven, QIODevice::WriteOnly); ds << qint64(11) << quint8(1); }
        const qsizetype at = bytes.lastIndexOf(idEleven);
        QVERIFY(at > 0);
        bytes[at + 7] = 3; // both entries now claim node 3

        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        pm.initialConditionData().setNodeHead(2, 6.0);
        QCOMPARE(loadBytes(bytes).error, Err::BadBody);
        QCOMPARE(pm.initialConditionData().overrideCount(), size_t(1));
        QCOMPARE(pm.initialConditionData().getNodeHead(2), 6.0);
    }

    // Invalid initial conditions must never be committed: the file would not reopen.
    void initialConditions_saveWithInvalidDataKeepsExistingFileAndStaysDirty() {
        auto& pm = Module::ProjectManager::instance();
        setUpInitialConditions();
        const QString path = dir_.filePath("keep.vsp");
        QVERIFY(Module::saveProjectFile(path, QByteArray()).ok());
        const QByteArray before = readAll(path);

        auto data = pm.initialConditionData().serialize();
        Model::State bad;
        bad.setConcentration(-1.0);
        data.nodeOverrides[1] = bad;
        pm.initialConditionData().deserialize(data); // bypasses the setters, as only a damaged state can
        pm.markDirty();

        const auto saved = Module::saveProjectFile(path, QByteArray());
        QCOMPARE(saved.error, SaveErr::WriteFailed);
        QCOMPARE(readAll(path), before);
        QVERIFY(pm.isDirty());
    }

    void optionalSectionsRoundTripInOrderAndRejectReorderedTail() {
        auto& project = Module::ProjectManager::instance();
        setUpInitialConditions();
        Model::MaterialDefinition material(0, "sand");
        const int id = project.addMaterial(material);
        QVERIFY(id > 0);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        QVERIFY(project.updateMaterial(id, material));
        QVERIFY(project.materialData().setCachedRandomFields({
            {id, Model::HydroProperty::Kx, {0.0, std::log(2.0)}}}));
        QVERIFY(project.assignMaterialToCells({0, 1}, id));
        CellEdit::setProperty(project, 0, Model::HydroProperty::Kx, 0.01);
        Model::HardDataPoint point;
        point.x = 1.25;
        point.porosity = 0.25;
        project.hardData().addDataPoint(point);

        const QByteArray bytes = savedBytes(false);
        const auto initialAt = bytes.lastIndexOf("ICND");
        const auto randomAt = bytes.lastIndexOf("RFLD");
        const auto cellsAt = bytes.lastIndexOf("CELL");
        const auto hardAt = bytes.lastIndexOf("HARD");
        QVERIFY(initialAt > Module::kProjectHeaderBytes);
        QVERIFY(initialAt < randomAt && randomAt < cellsAt && cellsAt < hardAt);

        project.newProject();
        QVERIFY(loadBytes(bytes).ok());
        verifyInitialConditions();
        QCOMPARE(project.gridData().getCellProperty(0, Model::HydroProperty::Kx), 0.01);
        QCOMPARE(project.materialData().cachedRandomFields().size(), size_t(1));
        QCOMPARE(project.hardData().count(), 1);
        QCOMPARE(savedBytes(false), bytes);

        project.initialConditionData().setUniformHead(9.0);
        const QByteArray reordered = bytes.left(cellsAt) + bytes.mid(hardAt) + bytes.mid(cellsAt, hardAt - cellsAt);
        for (const auto& damaged : {reordered, bytes + "HARD", bytes + "HA"}) {
            QCOMPARE(loadBytes(damaged).error, Err::BadBody);
            QCOMPARE(project.initialConditionData().uniformHead(), 9.0);
            QVERIFY(project.isDirty());
        }
    }

    void viewBlockWithReservedTag_failsAndKeepsExistingFileAndDirtyState() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject(); // earlier cases leave deliberately invalid data behind
        const QString path = dir_.filePath("keep_view.vsp");
        QVERIFY(Module::saveProjectFile(path, QByteArray()).ok());
        const QByteArray before = readAll(path);
        pm.markDirty();

        for (const QByteArray& tag : {QByteArray("ICND"), QByteArray("RFLD"), QByteArray("CELL"), QByteArray("HARD")}) {
            const auto saved = Module::saveProjectFile(path, tag);
            QCOMPARE(saved.error, SaveErr::BadViewBlock);
            QCOMPARE(readAll(path), before);
            QVERIFY(pm.isDirty());
        }
    }

    void viewBlockWithReservedTag_loadFailsAndKeepsOpenProject() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        const QString path = dir_.filePath("reserved_view.vsp");
        QVERIFY(Module::saveProjectFile(path, QByteArray("view")).ok());
        const QByteArray valid = readAll(path);
        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));

        for (const QByteArray& tag : {QByteArray("ICND"), QByteArray("RFLD"), QByteArray("CELL"), QByteArray("HARD")}) {
            QByteArray damaged = valid;
            damaged.replace(damaged.size() - 4, 4, tag);
            const auto result = loadBytes(damaged);
            QCOMPARE(result.error, Err::BadBody);
            QVERIFY(result.viewBlock.isEmpty());
            QCOMPARE(pm.gridData().nx(), 3);
        }
    }

    // ---- cell-to-Material assignment: Material data is the only owner ----

    void savedGridMaterialSlotIsWrittenFromMaterialData() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "m"));
        QVERIFY(pm.assignMaterialToCells({1}, id));
        const auto& materials = pm.materialData();
        QVERIFY(materials.getCellMaterialId(0) != id);
        const auto slot = gridMaterialSlot(savedBytes(false));
        QCOMPARE(slot.values, (QList<qint32>{materials.getCellMaterialId(0), id, materials.getCellMaterialId(2)}));
    }

    void loadIgnoresTheGridMaterialSlot() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "m"));
        QVERIFY(pm.assignMaterialToCells({1}, id));
        const QByteArray good = savedBytes(false);
        const int other = pm.materialData().getCellMaterialId(0);
        QVERIFY(other != id);

        // A slot that disagrees, and one longer than the grid: both must load as the Material data says.
        for (const QList<qint32>& slot : {QList<qint32>{id, 0, id}, QList<qint32>{9, 9, 9, 9, 9, 9, 9}}) {
            pm.newProject();
            QCOMPARE(loadBytes(withGridMaterialSlot(good, slot)).error, Err::None);
            QCOMPARE(pm.materialData().getCellMaterialId(0), other);
            QCOMPARE(pm.materialData().getCellMaterialId(1), id);
            QCOMPARE(pm.materialData().getCellMaterialId(2), other);
        }
    }

    void examplesWriteTheGridMaterialSlotFromMaterialData_data() {
        QTest::addColumn<QString>("example");
        QTest::newRow("test1") << "test1.vsp";
        QTest::newRow("test2") << "test2.vsp";
    }

    void examplesWriteTheGridMaterialSlotFromMaterialData() {
        QFETCH(QString, example);
        QVERIFY(Module::loadProjectFile(TstVspRoundTrip::example(example)).ok());
        const auto& materials = Module::ProjectManager::instance().materialData();
        const auto slot = gridMaterialSlot(savedBytes(false));
        QVERIFY(!slot.values.isEmpty());
        for (int cell = 0; cell < slot.values.size(); ++cell)
            QCOMPARE(slot.values[cell], materials.getCellMaterialId(cell));
    }

    void offsetZeroAndValidOffsetsStillLoad() {
        QVERIFY(Module::loadProjectFile(example("test1.vsp")).ok());
        QVERIFY(Module::loadProjectFile(example("test2.vsp")).ok());
        const QByteArray noView = savedBytes(false);
        QCOMPARE(loadBytes(noView).error, Err::None);
    }
};

QTEST_APPLESS_MAIN(TstVspRoundTrip)
#include "tst_vsp_roundtrip.moc"

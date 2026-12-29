#include "SimulationEligibility.h"
#include <QtTest/QtTest>
#include <cmath>
#include "GridAxisEdit.h"
#include <QUndoStack>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include "ModelSettings.h"
#include "TimeStepData.h"
#include <QScopedValueRollback>
#include <QTextStream>
#include "CellEdit.h"
#include "ProjectManager.h"
#include "ProjectCodec.h"
#include "../Module/src/CellProvenance.h"
#include "ProjectFile.h"
#include "WellData.h"
#include "UndoCommands.h"
#include "../Module/src/GridEditLifecycle.h"
#include "MaterialData.h"
#include "GridData.h"
#include "BoundaryConditionData.h"
#include "Stress.h"
#include "StressData.h"
#include "InitialConditionData.h"
#include <vtkUnstructuredGrid.h>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <set>
#include <stdexcept>
#include <tuple>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include <functional>

// Receiver for projectReplaced (string-connected, so a Module without the signal still compiles).
class ReplacedProbe : public QObject {
    Q_OBJECT
public:
    std::function<void()> fire;
public slots:
    void run() { fire(); }
};

// Project edits through ProjectManager's undo stack. Module-linked, no GUI.
namespace {
bool loadBody(Module::ProjectManager& pm, QDataStream& in) {
  auto contents = Module::decodeProject(in);
  if (!contents) return false;
  pm.replaceContents(*contents);
  return true;
}
} // namespace

class TstProjectEdits : public QObject {
    Q_OBJECT

private:
    // A fresh Project with a unit-spaced grid of nx by ny by nz cells.
    static bool newUnitGrid(Module::ProjectManager& pm, int nx, int ny, int nz) {
        pm.newProject();
        return pm.createNewGrid(nx, ny, nz, 1.0, 1.0, 1.0);
    }

    static int materialIdOf(Module::ProjectManager& pm, long cell) {
        const auto& all = pm.materialData().getAllCellAssignments();
        const auto it = all.find(cell);
        return it == all.end() ? 0 : it->second;
    }
    static double kx(Module::ProjectManager& pm, long cell) {
        return pm.getCellProperties(cell).getValue(Model::HydroProperty::Kx);
    }

    static void compareCellProperties(const Module::ProjectManager& pm,
                                      const std::vector<Model::HydroPropertySet>& expected) {
        QCOMPARE(pm.gridData().cellPropertyCount(), std::ssize(expected));
        const auto bits = [](double value) { return std::bit_cast<std::uint64_t>(value); };
        for (int cell = 0; cell < pm.gridData().cellPropertyCount(); ++cell) {
            const auto actual = pm.getCellProperties(cell);
            for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
                const auto& a = actual.properties[i];
                const auto& b = expected[cell].properties[i];
                QCOMPARE(bits(a.mean), bits(b.mean));
                QCOMPARE(bits(a.variance), bits(b.variance));
                QCOMPARE(a.isRandom, b.isRandom);
                QCOMPARE(a.seed, b.seed);
                QCOMPARE(a.covarianceType, b.covarianceType);
                QCOMPARE(bits(a.correlationScaleX), bits(b.correlationScaleX));
                QCOMPARE(bits(a.correlationScaleY), bits(b.correlationScaleY));
                QCOMPARE(bits(a.correlationScaleZ), bits(b.correlationScaleZ));
                QVERIFY(a.property == b.property);
            }
        }
    }

    // Populates every member of the replaceable state; observeEveryMember() reads them back from outside.
    static int populateEveryMember(Module::ProjectManager& pm) {
        constexpr auto kxProperty = Model::HydroProperty::Kx;
        pm.newProject();
        if (!pm.createNewGrid(4, 1, 1, 1.0, 1.0, 1.0)) return -1;
        Model::MaterialDefinition sand(0, "Sand");
        sand.setHomogeneous(false);
        sand.setProperty(kxProperty, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                        1.0, 1.0, 1.0, kxProperty));
        const int sandId = pm.addMaterial(sand);
        pm.materialData().setCachedRandomFields({{sandId, kxProperty, {0.1, 0.2, 0.3, 0.4}}});
        pm.assignMaterialToCells({0, 1, 2, 3}, sandId); // after the field, so the cells inherit it
        CellEdit::setProperty(pm, 2, kxProperty, 42.0);
        const int firstStress = pm.stressData().getAllStresses().front().id;
        const int secondStress = pm.addStress(Model::Stress());
        const int bc = pm.addBC(Model::BoundaryCondition("Fixed head", Model::BCType::Head));
        for (const int stress : {firstStress, secondStress}) {
            pm.stressData().setCurrentStress(stress);
            pm.assignBCToNodes(bc, {stress == firstStress ? 1L : 2L});
        }
        pm.initialConditionData().setNodeHead(3, 52.0);
        return sandId;
    }

    struct Observed {
        std::vector<Model::HydroPropertySet> properties;
        Model::CellPropertyMasks masks;
        std::unordered_map<long, int> assignments;
        std::vector<Model::MaterialData::CachedRandomField> fields;
        std::map<int, std::map<long, int>> bc;
        double head3 = 0.0;
        size_t materials = 0, stresses = 0, bcs = 0;
    };
    static Observed observeEveryMember(const Module::ProjectManager& pm) {
        Observed seen{pm.gridData().cellProperties(), pm.gridData().cellPropertyMasks(),
                      pm.materialData().getAllCellAssignments(), pm.materialData().cachedRandomFields(),
                      pm.nodeSnapshot().bc};
        seen.head3 = pm.initialConditionData().getNodeHead(3);
        seen.materials = pm.materialData().getAllMaterials().size();
        seen.stresses = pm.stressData().getAllStresses().size();
        seen.bcs = pm.bcData().getAllBCs().size();
        return seen;
    }
    static void compareObserved(const Module::ProjectManager& pm, const Observed& expected) {
        const auto actual = observeEveryMember(pm);
        compareCellProperties(pm, expected.properties);
        QVERIFY2(actual.masks == expected.masks, "cell masks differ");
        QVERIFY2(actual.assignments == expected.assignments, "Material assignments differ");
        QCOMPARE(actual.fields.size(), expected.fields.size());
        for (size_t i = 0; i < actual.fields.size(); ++i) QCOMPARE(actual.fields[i].values, expected.fields[i].values);
        QVERIFY2(actual.bc == expected.bc, "BC assignments differ");
        QCOMPARE(actual.head3, expected.head3);
        QCOMPARE(actual.materials, expected.materials);
        QCOMPARE(actual.stresses, expected.stresses);
        QCOMPARE(actual.bcs, expected.bcs);
    }

private slots:
    void meshForDisplay_data() {
        QTest::addColumn<int>("cachedCellCount");
        QTest::newRow("matching") << 3;
        QTest::newRow("missing") << -1;
        QTest::newRow("wrong-size") << 1;
    }

    void meshForDisplay() {
        QFETCH(int, cachedCellCount);
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        vtkSmartPointer<vtkUnstructuredGrid> coarse = pm.gridData().grid();
        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 3));
        if (cachedCellCount == -1) pm.gridData().setGrid(nullptr);
        if (cachedCellCount == 1) pm.gridData().setGrid(coarse);
        vtkSmartPointer<vtkUnstructuredGrid> cached = pm.gridData().grid();

        auto* mesh = pm.meshForDisplay();

        QVERIFY(mesh);
        QCOMPARE(mesh->GetNumberOfCells(), vtkIdType{3});
        if (cachedCellCount == 3) {
            QCOMPARE(mesh, cached.GetPointer());
        } else {
            QVERIFY(mesh != cached.GetPointer());
        }
        QCOMPARE(pm.gridData().grid(), mesh);
        QCOMPARE(pm.meshForDisplay(), mesh);
    }

    void singleNodeInitialStateCanBeUndone() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        pm.markClean();
        Model::State state;
        state.setHead(37.0);
        QVERIFY(pm.setNodeInitialState(0, state));
        QVERIFY(pm.isDirty());
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(!pm.initialConditionData().hasNodeOverride(0));
        QVERIFY(!pm.isDirty());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(pm.initialConditionData().getNodeState(0), state);
    }

    // #283: material add and update are undoable, so these expectations changed.
    void matchingValueEditedBetweenGridUndoRedoRemainsManual() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::MaterialDefinition original(0, "original");
        original.setProperty(Model::HydroProperty::Kx, 1.0);
        const int originalId = pm.addMaterial(original);
        Model::MaterialDefinition replacement(0, "replacement");
        replacement.setProperty(Model::HydroProperty::Kx, 3.0);
        const int replacementId = pm.addMaterial(replacement);
        QVERIFY(pm.assignMaterialToCells({0}, originalId));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QVERIFY(pm.undoStack()->undo());
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 1.0);
        QVERIFY(pm.undoStack()->redo());
        QVERIFY(pm.assignMaterialToCells({0, 1}, replacementId));
        original.setProperty(Model::HydroProperty::Kx, 2.0);
        QVERIFY(pm.updateMaterial(originalId, original));
        QVERIFY(pm.undoStack()->undo()); // the material edit
        QVERIFY(pm.undoStack()->undo()); // the assignment
        QCOMPARE(kx(pm, 0), 1.0);
        QCOMPARE(kx(pm, 1), 1.0);
    }

    // #283: material add and update are undoable, so these expectations changed.
    void explicitMatchingValueSurvivesRefinementUndoRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::MaterialDefinition original(0, "original");
        original.setProperty(Model::HydroProperty::Kx, 1.0);
        const int originalId = pm.addMaterial(original);
        Model::MaterialDefinition replacement(0, "replacement");
        replacement.setProperty(Model::HydroProperty::Kx, 3.0);
        const int replacementId = pm.addMaterial(replacement);
        QVERIFY(pm.assignMaterialToCells({0}, originalId));
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 1.0);
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->redo());
        QVERIFY(pm.assignMaterialToCells({0, 1}, replacementId));
        original.setProperty(Model::HydroProperty::Kx, 2.0);
        QVERIFY(pm.updateMaterial(originalId, original));
        QVERIFY(pm.undoStack()->undo()); // the material edit
        QVERIFY(pm.undoStack()->undo()); // the assignment
        QCOMPARE(kx(pm, 0), 1.0);
        QCOMPARE(kx(pm, 1), 1.0);
    }

    void laterMatchingOverrideSurvivesRefinementUndoRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::MaterialDefinition material(0, "material");
        material.setProperty(Model::HydroProperty::Kx, 1.0);
        const int materialId = pm.addMaterial(material);
        QVERIFY(pm.assignMaterialToCells({0}, materialId));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 1.0);
        const auto checkCell = [&](long cellId) {
            QCOMPARE(kx(pm, cellId), 1.0);
            const auto mask = pm.gridData().cellPropertyMask(cellId);
            QVERIFY(mask[static_cast<int>(Model::HydroProperty::Kx)]);
            QVERIFY(!mask[static_cast<int>(Model::HydroProperty::Ky)]);
        };
        QVERIFY(pm.undoStack()->undo());
        checkCell(0);
        QVERIFY(pm.undoStack()->redo());
        checkCell(0);
        checkCell(1);
    }

    // #283: material add and update are undoable, so these expectations changed.
    void explicitMatchingValueSurvivesProjectReload() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::MaterialDefinition original(0, "original");
        original.setProperty(Model::HydroProperty::Kx, 1.0);
        const int originalId = pm.addMaterial(original);
        Model::MaterialDefinition replacement(0, "replacement");
        replacement.setProperty(Model::HydroProperty::Kx, 3.0);
        const int replacementId = pm.addMaterial(replacement);
        QVERIFY(pm.assignMaterialToCells({0}, originalId));
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 1.0);
        QTemporaryDir directory;
        const auto path = directory.filePath("override.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        QVERIFY(Module::loadProjectFile(path).ok());
        QVERIFY(pm.assignMaterialToCells({0}, replacementId));
        original.setProperty(Model::HydroProperty::Kx, 2.0);
        QVERIFY(pm.updateMaterial(originalId, original));
        QVERIFY(pm.undoStack()->undo()); // the material edit
        QVERIFY(pm.undoStack()->undo()); // the assignment
        QCOMPARE(kx(pm, 0), 1.0);
    }

    // #283: material add and update are undoable, so these expectations changed.
    void explicitCellValueMatchingMaterialSurvivesAssignmentUndo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::MaterialDefinition original(0, "original");
        original.setProperty(Model::HydroProperty::Kx, 1.0);
        const int originalId = pm.addMaterial(original);
        Model::MaterialDefinition replacement(0, "replacement");
        replacement.setProperty(Model::HydroProperty::Kx, 3.0);
        const int replacementId = pm.addMaterial(replacement);
        QVERIFY(pm.assignMaterialToCells({0}, originalId));
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 1.0);
        QVERIFY(pm.assignMaterialToCells({0}, replacementId));
        original.setProperty(Model::HydroProperty::Kx, 2.0);
        QVERIFY(pm.updateMaterial(originalId, original));
        QVERIFY(pm.undoStack()->undo()); // the material edit
        QVERIFY(pm.undoStack()->undo()); // the assignment
        QCOMPARE(kx(pm, 0), 1.0);
    }

    void estimateFlagIsIgnoredInForwardRuns() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        material.setPropertyEstimation(Model::HydroProperty::Kx, true);
        QVERIFY(pm.updateMaterial(id, material));
        const auto spread = [&](const bool inverse) {
            std::vector<double> values;
            for (int cell = 0; cell < 4; ++cell)
                values.push_back(pm.materialData().getCellPropertyValue(cell, id, Model::HydroProperty::Kx, inverse));
            return std::set<double>(values.begin(), values.end()).size();
        };
        // Forward: Estimate is not in effect, so the property varies from cell to cell.
        QVERIFY(spread(false) > 1);
        // Inverse: an estimated property uses its mean.
        QCOMPARE(spread(true), size_t(1));
    }

    // A file saved before the Estimate rule change holds no field for an Estimate property. Turning Estimate off
    // must generate the missing field, not keep the mean.
    void disablingEstimateRegeneratesMissingField() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        material.setPropertyEstimation(Model::HydroProperty::Kx, true);
        QVERIFY(pm.updateMaterial(id, material));
        pm.materialData().clearRandomFieldsForMaterial(id);

        material.setPropertyEstimation(Model::HydroProperty::Kx, false);
        QVERIFY(pm.updateMaterial(id, material));
        std::set<double> values;
        for (int cell = 0; cell < 4; ++cell)
            values.insert(pm.materialData().getCellPropertyValue(cell, id, Model::HydroProperty::Kx, false));
        QVERIFY2(values.size() > 1, "Disabling Estimate left every Cell at the mean");
    }

    // Stored Cell values follow the model type: an estimated property uses its mean in an inverse run and its
    // random field in a forward run. Explicit overrides stay.
    void modelTypeSwitchRefreshesInheritedCellValues() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        material.setPropertyEstimation(Model::HydroProperty::Kx, true);
        QVERIFY(pm.updateMaterial(id, material));
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3}, id));
        auto edited = pm.getCellProperties(3);
        edited.setValue(Model::HydroProperty::Kx, 7.0);
        CellEdit::setProperties(pm, 3, edited); // explicit override
        const auto spread = [&] {
            std::set<double> values;
            for (long cell = 0; cell < 3; ++cell) values.insert(kx(pm, cell));
            return values.size();
        };
        QVERIFY(spread() > 1);

        auto settings = pm.modelSettings();
        settings.setModelType(Model::ModelSettings::ModelType::Inverse);
        pm.updateModelSettings(settings);
        QCOMPARE(spread(), size_t(1));
        QCOMPARE(kx(pm, 0), 1e-3);
        QCOMPARE(kx(pm, 3), 7.0);

        settings.setModelType(Model::ModelSettings::ModelType::Forward);
        pm.updateModelSettings(settings);
        QVERIFY(spread() > 1);
        QCOMPARE(kx(pm, 3), 7.0);
    }

    // Re-assigning the Material a cell already has is a change when the cell carries an override, even one that
    // equals the Material value: assignment resets to Material and clears the mask.
    // #283: material add and update are undoable, so these expectations changed.
    void sameMaterialReassignClearsOverrideThatMatchesMaterial() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::MaterialDefinition sand(0, "sand");
        sand.setProperty(Model::HydroProperty::Kx, 1.0);
        const int sandId = pm.addMaterial(sand);
        QVERIFY(pm.assignMaterialToCells({0}, sandId));
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 1.0);
        QVERIFY(pm.gridData().cellPropertyMask(0).test(static_cast<size_t>(Model::HydroProperty::Kx)));

        int changed = -1;
        QVERIFY(pm.assignMaterialToCells({0}, sandId, &changed));
        QCOMPARE(changed, 1);
        QVERIFY(pm.gridData().cellPropertyMask(0).none());

        sand.setProperty(Model::HydroProperty::Kx, 2.0);
        QVERIFY(pm.updateMaterial(sandId, sand));
        QCOMPARE(kx(pm, 0), 2.0);

        // Undo reverts the material edit, then the re-assign, and the override comes back.
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.gridData().cellPropertyMask(0).test(static_cast<size_t>(Model::HydroProperty::Kx)));
        QCOMPARE(kx(pm, 0), 1.0);
        QVERIFY(pm.undoStack()->redo());
        QVERIFY(pm.undoStack()->redo());
        QVERIFY(pm.gridData().cellPropertyMask(0).none());
        QCOMPARE(kx(pm, 0), 2.0);
    }

    // One NaN rule: a cell value bit-identical to its Material default is inherited, NaN or not, in every path.
    // #283: material add and update are undoable, so these expectations changed.
    void nanMaterialDefaultStaysInheritedThroughGridUndo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::MaterialDefinition material(0, "nan");
        material.setProperty(Model::HydroProperty::Kx, std::numeric_limits<double>::quiet_NaN());
        const int id = pm.addMaterial(material);
        QVERIFY(id > 0);
        QVERIFY(pm.assignMaterialToCells({0}, id));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QVERIFY(pm.undoStack()->undo());
        material.setProperty(Model::HydroProperty::Kx, 2.0);
        QVERIFY(pm.updateMaterial(id, material));
        QCOMPARE(kx(pm, 0), 2.0);
        QVERIFY(pm.gridData().cellPropertyMask(0).none());
    }

    void nanMaterialDefaultStaysInheritedThroughSaveAndLoad() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::MaterialDefinition material(0, "nan");
        material.setProperty(Model::HydroProperty::Kx, std::numeric_limits<double>::quiet_NaN());
        const int id = pm.addMaterial(material);
        QVERIFY(pm.assignMaterialToCells({0}, id));
        QTemporaryDir directory;
        const auto path = directory.filePath("nan.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        QVERIFY(Module::loadProjectFile(path).ok());
        QVERIFY(pm.gridData().cellPropertyMask(0).none());
        material.setProperty(Model::HydroProperty::Kx, 2.0);
        QVERIFY(pm.updateMaterial(id, material));
        QCOMPARE(kx(pm, 0), 2.0);
    }

    void materialEditUpdatesInheritedCellsAndKeepsOverridesThroughSaveAndLoad() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        Model::MaterialDefinition material(0, "material");
        material.setProperty(Model::HydroProperty::Kx, 1.0);
        const int id = pm.addMaterial(material);
        QVERIFY(pm.assignMaterialToCells({0, 1}, id));
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 5.0);
        QTemporaryDir directory;
        const auto path = directory.filePath("override.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        QVERIFY(Module::loadProjectFile(path).ok());
        material.setProperty(Model::HydroProperty::Kx, 2.0);
        QVERIFY(pm.updateMaterial(id, material));
        QCOMPARE(kx(pm, 0), 5.0);
        QCOMPARE(kx(pm, 1), 2.0);
        QVERIFY(pm.gridData().cellPropertyMask(0)[static_cast<int>(Model::HydroProperty::Kx)]);
        QVERIFY(pm.gridData().cellPropertyMask(1).none());
    }

    void gridPropertyUpdateUsesBaseRandomSamplesForRefinedCells() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 2));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        QVERIFY(pm.updateMaterial(id, material));
        QVERIFY(pm.materialData().setCachedRandomFields({
            {id, Model::HydroProperty::Kx, {0.0, std::log(2.0), std::log(3.0), std::log(4.0),
                                             std::log(5.0), std::log(6.0), std::log(7.0), std::log(8.0)}}}));
        QVERIFY(pm.assignMaterialToCells({0, 7}, id));
        QCOMPARE(kx(pm, 0), 1.0);
        QCOMPARE(kx(pm, 7), 8.0);

        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QVERIFY(GridAxisEdit::refine(pm, 'Y', 1, 1, 3));
        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 4));
        QVERIFY(pm.materialData().setCachedRandomFields({
            {id, Model::HydroProperty::Kx, {0.0, std::log(2.0), std::log(3.0), std::log(4.0),
                                             std::log(5.0), std::log(6.0), std::log(7.0), std::log(8.0)}}}));
        const std::vector<long> cells{0, 1, 2, 4, 11, 47, 48, 59};
        const std::vector<double> samples{1, 1, 2, 3, 4, 4, 5, 8};
        QVERIFY(pm.assignMaterialToCells(cells, id));
        for (size_t i = 0; i < cells.size(); ++i) QCOMPARE(kx(pm, cells[i]), samples[i]);
    }

    void setCellWithBadIndexLeavesOverrideMaskUntouched() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        auto& grid = pm.gridData();
        Model::CellPropertyMask mask;
        mask.set(static_cast<size_t>(Model::HydroProperty::Kx));
        QVERIFY_THROWS_EXCEPTION(std::out_of_range, grid.setCell(2, Model::HydroPropertySet(), mask));
        QVERIFY_THROWS_EXCEPTION(std::out_of_range, grid.setCell(-1, Model::HydroPropertySet(), mask));
        QVERIFY(grid.cellPropertyMasks().empty());
    }

    void manualCellEditsNotifyPropertyViews() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        QSignalSpy changed(&pm.gridData(), &Model::GridData::cellPropertiesChanged);
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 0.5);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(pm.getCellProperty(0, Model::HydroProperty::Kx), 0.5);
        auto properties = pm.getCellProperties(0);
        properties.setValue(Model::HydroProperty::Kx, 0.75);
        CellEdit::setProperties(pm, 0, properties);
        QCOMPARE(changed.count(), 2);
        QCOMPARE(pm.getCellProperty(0, Model::HydroProperty::Kx), 0.75);
    }

    void manualCellEditAfterUndoSurvivesRefinementRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QVERIFY(pm.undoStack()->undo());
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 42.0);
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(pm.getCellProperty(0, Model::HydroProperty::Kx), 42.0);
        QCOMPARE(pm.getCellProperty(1, Model::HydroProperty::Kx), 42.0);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(pm.getCellProperty(0, Model::HydroProperty::Kx), 42.0);
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(pm.getCellProperty(1, Model::HydroProperty::Kx), 42.0);
    }

    void applyUniformInitialConditionsCanBeUndone() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        auto& initial = pm.initialConditionData();
        Model::State original;
        original.setHead(37.0);
        QVERIFY(pm.setNodeInitialState(0, original));
        pm.markClean();
        QVERIFY(pm.applyUniformToAllNodes(0.25, 0.5));
        QCOMPARE(initial.overrideCount(), size_t(8));
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(initial.overrideCount(), size_t(1));
        QCOMPARE(initial.getNodeState(0), original);
        QVERIFY(!pm.isDirty());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(initial.getNodeState(1).flux().value_or(0.0), 0.25);
    }

    void importedInitialStatesAreOneUndoableEdit() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::State original;
        original.setPressureHead(3.0);
        QVERIFY(pm.setNodeInitialState(0, original));
        pm.markClean();
        Model::State imported;
        imported.setHead(12.0);
        imported.setConcentration(2.0);
        QVERIFY(pm.replaceNodeInitialStates({{0, imported}, {1, imported}}));
        QCOMPARE(pm.initialConditionData().getNodeState(0), imported);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(pm.initialConditionData().getNodeState(0), original);
        QVERIFY(!pm.initialConditionData().hasNodeOverride(1));
        QVERIFY(!pm.isDirty());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(pm.initialConditionData().getNodeState(1), imported);
    }

    // Initial-condition file: the rows are parsed in Model, committed by ProjectManager as one undo step.
    static std::string writeText(const QTemporaryDir& dir, const QString& text) {
        const QString path = dir.filePath("ic.dat");
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return {};
        file.write(text.toUtf8());
        return path.toStdString();
    }

    void initialConditionFileSkipsBadRowsAndMergesTheRest() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::State kept;
        kept.setHead(5.0);
        QVERIFY(pm.setNodeInitialState(0, kept));
        pm.markClean();
        QTemporaryDir dir;
        const std::string path = writeText(dir,
            "# comment\n"
            "1 12.0 0.5 2.0 0.1\n"
            "1 12.0 0.5\n"        // line 3: too few columns
            "x 1 1 1 1\n"         // line 4: not a number
            "1 1.0 0.0 -2.0 0.0\n" // line 5: negative concentration
            "99 1 1 1 1\n");      // line 6: node not in the grid
        Model::InitialConditionFileReport report;
        std::string error;
        QVERIFY2(pm.importInitialConditionsFromFile(path, report, error), error.c_str());
        QCOMPARE(report.imported, 1);
        QCOMPARE(report.skipped, 4);
        QCOMPARE(report.firstSkippedLine, 3);
        QCOMPARE(pm.initialConditionData().getNodeState(1).head().value_or(0.0), 12.0);
        QCOMPARE(pm.initialConditionData().getNodeState(0), kept); // absent from the file: kept
        QVERIFY(pm.undoStack()->undo());                           // one step
        QVERIFY(!pm.initialConditionData().hasNodeOverride(1));
        QCOMPARE(pm.initialConditionData().getNodeState(0), kept);
    }

    void initialConditionFileWithoutGridOrFileIsRefused() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QTemporaryDir dir;
        const std::string path = writeText(dir, "0 1 1 1 1\n");
        Model::InitialConditionFileReport report;
        std::string error;
        QVERIFY(!pm.importInitialConditionsFromFile(path, report, error));
        QVERIFY(error.find("grid") != std::string::npos);
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        error.clear();
        QVERIFY(!pm.importInitialConditionsFromFile(dir.filePath("missing.dat").toStdString(), report, error));
        QVERIFY(!error.empty());
    }

    void initialConditionExportWritesOnlyOverridesAndRoundTrips() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::State a;
        a.setHead(7.0);
        a.setFlux(0.25);
        a.setConcentration(3.0);
        a.setSoluteFlux(0.5);
        QVERIFY(pm.setNodeInitialState(2, a));
        QTemporaryDir dir;
        const std::string path = dir.filePath("out.dat").toStdString();
        std::string error;
        QVERIFY2(pm.exportInitialConditionsToFile(path, error), error.c_str());
        QFile file(QString::fromStdString(path));
        QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
        int rows = 0;
        while (!file.atEnd()) {
            const QByteArray line = file.readLine().trimmed();
            if (!line.isEmpty() && line[0] != '#') ++rows;
        }
        QCOMPARE(rows, 1); // one row, not one per node
        pm.newProject();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::InitialConditionFileReport report;
        QVERIFY2(pm.importInitialConditionsFromFile(path, report, error), error.c_str());
        QCOMPARE(pm.initialConditionData().overrideCount(), size_t(1));
        const Model::State back = pm.initialConditionData().getNodeState(2);
        QCOMPARE(back.head().value_or(0.0), 7.0);
        QCOMPARE(back.flux().value_or(0.0), 0.25);
        QCOMPARE(back.concentration().value_or(0.0), 3.0);
        QCOMPARE(back.soluteFlux().value_or(0.0), 0.5);
    }

    void initialConditionExportKeepsTinyValuesAndInheritance() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::State tiny;
        tiny.setHead(3.0e-9);
        tiny.setConcentration(4.0e-9);
        QVERIFY(pm.setNodeInitialState(2, tiny));
        Model::State headOnly;
        headOnly.setHead(7.0);
        QVERIFY(pm.setNodeInitialState(3, headOnly));
        QTemporaryDir dir;
        const std::string path = dir.filePath("keep.dat").toStdString();
        std::string error;
        QVERIFY2(pm.exportInitialConditionsToFile(path, error), error.c_str());
        pm.newProject();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        Model::InitialConditionFileReport report;
        QVERIFY2(pm.importInitialConditionsFromFile(path, report, error), error.c_str());
        QCOMPARE(report.skipped, 0);
        const auto& ic = pm.initialConditionData();
        QVERIFY(std::abs(ic.getNodeHead(2) - 3.0e-9) < 1e-15);       // not rounded to 0
        QVERIFY(std::abs(ic.getNodeConcentration(2) - 4.0e-9) < 1e-15);
        QVERIFY(!ic.getNodeState(3).concentration().has_value());    // unset stays unset
        QVERIFY(pm.setUniformInitialConcentration(5.0));
        QCOMPARE(ic.getNodeConcentration(3), 5.0);                   // still inherits the uniform value
    }

    void uniformInitialValuesCanBeUndone() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        pm.markClean();
        const double original = pm.initialConditionData().uniformHead();
        QVERIFY(pm.setUniformInitialHead(42.5));
        QCOMPARE(pm.initialConditionData().uniformHead(), 42.5);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(pm.initialConditionData().uniformHead(), original);
        QVERIFY(!pm.isDirty());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(pm.initialConditionData().uniformHead(), 42.5);
    }

    void initialConditionTableEditUndoRestoresOverrides() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        pm.markClean();
        Model::State edit;
        edit.setFlux(0.125);
        QVERIFY(pm.applyNodeInitialEdits({{0, edit}}));
        QCOMPARE(pm.initialConditionData().getNodeState(0).flux().value_or(0.0), 0.125);
        QVERIFY(pm.undoStack()->canUndo());
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(!pm.initialConditionData().hasNodeOverride(0));
        QVERIFY(!pm.isDirty());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(pm.initialConditionData().getNodeState(0).flux().value_or(0.0), 0.125);
    }

    // updateStress edits name and wells; node BCs have their own commands, so a stale copy must not revert them.
    void updateStress_keepsLiveNodeBCsAndStaysUndoable() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::Stress stale = *pm.stressData().getStress(stressId);
        pm.stressData().getStress(stressId)->assignBCToNode(5, 1); // live node BC the stale copy lacks
        pm.markClean();

        stale.name = "Renamed";
        pm.updateStress(stressId, stale);
        QCOMPARE(pm.stressData().getStress(stressId)->name, std::string("Renamed"));
        QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments.size(), size_t(1));
        QVERIFY(pm.undoStack()->canUndo());
        pm.undoStack()->undo();
        QCOMPARE(pm.stressData().getStress(stressId)->name, std::string("Stress01"));
        QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments.size(), size_t(1));
        QVERIFY(!pm.isDirty());
        pm.undoStack()->redo();
        QCOMPARE(pm.stressData().getStress(stressId)->name, std::string("Renamed"));
        QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments.size(), size_t(1));
    }

    // The stress dialog copies an empty assignment (no pumping, no monitoring) for every well not yet in the stress.
    // Such an entry must not make the whole save fail; the rename should be kept and the empty entry dropped.
    void updateStress_dropsEmptyWellAssignmentAndKeepsRename() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::WellDefinition well;
        well.setName("Unused");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        pm.markClean();

        Model::Stress edited = *pm.stressData().getStress(stressId);
        edited.name = "Renamed";
        Model::WellStressAssignment empty;
        empty.setWellId(wellId);
        empty.setActive(false);
        edited.assignWell(wellId, empty);
        pm.updateStress(stressId, edited);

        QCOMPARE(pm.stressData().getStress(stressId)->name, std::string("Renamed"));
        QVERIFY(!pm.stressData().getStress(stressId)->hasWell(wellId));
        QVERIFY(pm.isDirty());
    }

    // A stress that fails validation must be refused, reported to the caller, and leave the stored stress unchanged.
    void updateStress_refusesInvalidStressAndReportsIt() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        pm.markClean();

        Model::Stress edited = *pm.stressData().getStress(stressId);
        edited.name.clear();
        QVERIFY(!pm.updateStress(stressId, edited));
        QCOMPARE(pm.stressData().getStress(stressId)->name, std::string("Stress01"));
        QVERIFY(!pm.isDirty());
        QVERIFY(!pm.undoStack()->canUndo());
    }

    // A monitoring well switched off but still holding measured data is not unused: the save must be refused, not drop the data.
    void updateStress_keepsWellWithMeasuredDataWhenMonitoringOff() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        Model::WellStressAssignment monitored;
        monitored.setWellId(wellId);
        monitored.setActive(true);
        monitored.setMonitoring(true);
        monitored.setMeasuredHeads({Model::TimeValue{1.0, 2.0}});
        pm.stressData().getStress(stressId)->assignWell(wellId, monitored);
        pm.markClean();

        Model::Stress edited = *pm.stressData().getStress(stressId);
        edited.getWellAssignment(wellId)->setMonitoring(false);
        QVERIFY(!pm.updateStress(stressId, edited));
        QVERIFY(pm.stressData().getStress(stressId)->hasWell(wellId));
        QCOMPARE(pm.stressData().getStress(stressId)->getWellAssignment(wellId)->measuredHeads().size(), size_t(1));
        QVERIFY(!pm.isDirty());
    }

    // A name made only of spaces is not a name: the save must be refused and the stored name kept.
    void updateStress_rejectsBlankName() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        pm.markClean();

        Model::Stress edited = *pm.stressData().getStress(stressId);
        edited.name = "   ";
        QVERIFY(!pm.updateStress(stressId, edited));
        QCOMPARE(pm.stressData().getStress(stressId)->name, std::string("Stress01"));
        QVERIFY(!pm.isDirty());
    }

    void updateStress_trimsName() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::Stress edited = *pm.stressData().getStress(stressId);
        edited.name = "  Stress A  ";
        QVERIFY(pm.updateStress(stressId, edited));
        QCOMPARE(pm.stressData().getStress(stressId)->name, std::string("Stress A"));
    }

    // One whitespace rule for every save path: a name of tabs, vertical tabs or form feeds is blank.
    void updateStress_rejectsControlWhitespaceName() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::Stress edited = *pm.stressData().getStress(stressId);
        edited.name = "\v\f\t";
        QVERIFY(!pm.updateStress(stressId, edited));
        QCOMPARE(pm.stressData().getStress(stressId)->name, std::string("Stress01"));
    }

    // A save drops every well entry that holds no data, so an empty entry left in a stored stress goes too.
    void assignWellToStressDropsEmptyEntryForOtherWell() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::WellDefinition a;
        a.setName("A");
        const int wellA = pm.addWell(a);
        Model::WellDefinition b;
        b.setName("B");
        const int wellB = pm.addWell(b);
        pm.stressData().getStress(stressId)->wellAssignments[wellB] = Model::WellStressAssignment();

        Model::WellStressAssignment monitoring;
        monitoring.setWellId(wellA);
        monitoring.setMonitoring(true);
        QVERIFY(pm.assignWellToStress(stressId, wellA, monitoring));
        QVERIFY(pm.stressData().getStress(stressId)->hasWell(wellA));
        QVERIFY(!pm.stressData().getStress(stressId)->hasWell(wellB));
    }

    // #283/#42: assigning and removing a well on a stress are undoable (they go through updateStress).
    void wellAssignment_undoRedoRestoresTheStressAndTracksDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::WellDefinition well;
        well.setName("A");
        const int wellId = pm.addWell(well);
        pm.markClean();
        auto* stack = pm.undoStack();

        Model::WellStressAssignment monitoring;
        monitoring.setWellId(wellId);
        monitoring.setMonitoring(true);
        QVERIFY(pm.assignWellToStress(stressId, wellId, monitoring));
        QVERIFY(pm.stressData().getStress(stressId)->hasWell(wellId));
        QVERIFY(pm.isDirty());
        stack->undo();
        QVERIFY(!pm.stressData().getStress(stressId)->hasWell(wellId));
        QVERIFY(!pm.isDirty());
        stack->redo();
        QVERIFY(pm.stressData().getStress(stressId)->hasWell(wellId));

        pm.markClean();
        QVERIFY(pm.removeWellFromStress(stressId, wellId));
        QVERIFY(!pm.stressData().getStress(stressId)->hasWell(wellId));
        QVERIFY(pm.isDirty());
        stack->undo();
        QVERIFY(pm.stressData().getStress(stressId)->hasWell(wellId));
        QVERIFY(!pm.isDirty());
    }

    // A refused well edit must say why, even when the refusal comes from another well's entry.
    void removeWellFromStressReportsWhyRefused() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::WellDefinition bad;
        bad.setName("Bad");
        const int badId = pm.addWell(bad);
        Model::WellDefinition other;
        other.setName("Other");
        const int otherId = pm.addWell(other);
        Model::WellStressAssignment broken;
        broken.setWellId(badId);
        broken.setActive(true);
        broken.addPumpingRate(1.0, 1.0);
        broken.addPumpingRate(1.0, 2.0); // duplicate time: refused by the model
        pm.stressData().getStress(stressId)->assignWell(badId, broken);

        std::string why;
        QVERIFY(!pm.removeWellFromStress(stressId, otherId, &why));
        QVERIFY2(!why.empty(), "a refusal must carry a reason");
    }

    // A name is trimmed when a stress is created, so the stored name matches what later saves store.
    void addStressTrimsName() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::Stress stress;
        stress.name = "  Stress A  ";
        const int id = pm.addStress(stress);
        QVERIFY(id >= 0);
        QCOMPARE(pm.stressData().getStress(id)->name, std::string("Stress A"));
    }

    // The reason for a refused save must name the failing well, not show its internal id.
    void updateStress_namesFailingWellInReason() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::WellDefinition pump;
        pump.setName("Pump");
        const int wellId = pm.addWell(pump);
        Model::WellStressAssignment broken;
        broken.setWellId(wellId);
        broken.setActive(true);
        broken.addPumpingRate(1.0, 1.0);
        broken.addPumpingRate(1.0, 2.0); // duplicate time: refused by the model
        pm.stressData().getStress(stressId)->assignWell(wellId, broken);

        Model::Stress edited = *pm.stressData().getStress(stressId);
        edited.name = "Renamed";
        std::string why;
        QVERIFY(!pm.updateStress(stressId, edited, &why));
        QVERIFY2(why.find("Pump") != std::string::npos, why.c_str());
    }

    // A blank name is refused when a stress is created too, not just when it is edited.
    void addStressRejectsBlankName() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::Stress stress;
        stress.name = "   ";
        QCOMPARE(pm.addStress(stress), -1);
    }

    // The Model picks the next Stress name: numbered by count, skipping a name already in use after a rename.
    void nextStressNameSkipsNamesInUse() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QCOMPARE(pm.stressData().nextStressName(), std::string("Stress02"));
        Model::Stress stress;
        stress.name = "Stress02";
        pm.addStress(stress); // two stresses now, so count + 1 is 03
        pm.stressData().getStress(pm.stressData().getAllStresses().front().id)->name = "Stress03";
        QCOMPARE(pm.stressData().nextStressName(), std::string("Stress04"));
    }

    // A refused save says why, so the panel does not have to guess the cause.
    void updateStress_reportsWhyRefused() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::Stress edited = *pm.stressData().getStress(stressId);
        edited.name = " ";
        std::string why;
        QVERIFY(!pm.updateStress(stressId, edited, &why));
        QVERIFY2(why.find("name") != std::string::npos, why.c_str());
        QVERIFY(!pm.updateStress(stressId + 100, edited, &why));
        QVERIFY2(why.find("removed") != std::string::npos, why.c_str());
    }

    // The refusal kind tells the dialog what failed, so it does not re-derive the cause from the name rule.
    void updateStress_typesRefusalKind() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::Stress edited = *pm.stressData().getStress(stressId);
        edited.name = " ";
        std::string why;
        Module::StressRefusal kind = Module::StressRefusal::None;
        QVERIFY(!pm.updateStress(stressId, edited, &why, &kind));
        QVERIFY(kind == Module::StressRefusal::InvalidName);
        QVERIFY(!pm.updateStress(stressId + 100, edited, &why, &kind));
        QVERIFY(kind == Module::StressRefusal::Removed);
        edited.name = "Stress A";
        QVERIFY(pm.updateStress(stressId, edited, &why, &kind));
        QVERIFY(kind == Module::StressRefusal::None);
    }

    // A well assignment the model refuses must report false and leave the stress unchanged.
    void assignWellToStressReportsRefusal() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        Model::WellStressAssignment none; // no pumping and no monitoring
        none.setWellId(wellId);
        QVERIFY(!pm.assignWellToStress(stressId, wellId, none));
        QVERIFY(!pm.stressData().getStress(stressId)->hasWell(wellId));
    }

    // Model settings outside the solver limits are refused, and the stored settings stay unchanged.
    void updateModelSettings_refusesOutOfRangeIterations() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int before = pm.modelSettings().maxIterations();
        Model::ModelSettings settings = pm.modelSettings();
        settings.setMaxIterations(1); // below the minimum of 2 the solver accepts
        QVERIFY(!pm.updateModelSettings(settings));
        QCOMPARE(pm.modelSettings().maxIterations(), before);
        QVERIFY(!pm.isDirty());
    }

    // Every model-settings field the Settings panel edits is limited at the model, so a bad value is refused.
    void updateModelSettings_refusesOutOfRangeTransportAndTolerance() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::ModelSettings headBad = pm.modelSettings();
        headBad.setHeadTolerance(0.0);
        QVERIFY(!headBad.isValid());
        QVERIFY(!pm.updateModelSettings(headBad));

        Model::ModelSettings partBad = pm.modelSettings();
        partBad.setPartitioning(150.0); // the panel allows 0 to 100
        QVERIFY(!partBad.isValid());
        QVERIFY(!pm.updateModelSettings(partBad));

        Model::ModelSettings good = pm.modelSettings();
        good.setPartitioning(100.0);
        QVERIFY(good.isValid());
        QVERIFY(pm.updateModelSettings(good));
    }

    // Time-stepping values the Settings panel cannot enter are refused at the model too.
    void updateTimeStepSettings_refusesOutOfRangeValues() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        std::string why;
        QVERIFY(!pm.updateTimeStepSettings(1.0, 100000.0, 1.5, 200000.0, 10, &why)); // maximum step above 99999
        QVERIFY(!pm.updateTimeStepSettings(1.0, 10.0, 11.0, 200000.0, 10, &why));    // multiplier above 10
        QVERIFY(!pm.updateTimeStepSettings(1.0, 10.0, 1.5, 2000000.0, 10, &why));    // total time above 999999
        QVERIFY(!pm.updateTimeStepSettings(1.0, 10.0, 1.5, 200000.0, 101, &why));    // reduction factor above 100
        QVERIFY(pm.updateTimeStepSettings(1.0, 99999.0, 10.0, 999999.0, 100, &why));
    }

    // Inverse Control is limited at the model like the other settings, so ControlPanel edits can be refused.
    void updateModelSettings_refusesOutOfRangeInverseControl() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::ModelSettings settings = pm.modelSettings();
        auto control = settings.inverseControl();
        control.varianceTolerance = 5.0; // above the limit of 1.0
        settings.setInverseControl(control);
        QVERIFY(!settings.isValid());
        QVERIFY(!pm.updateModelSettings(settings));
        QVERIFY(pm.modelSettings().inverseControl().isValid());
    }

    // Moving a stress to the place it already holds, or writing back a well whose id is unset, leaves the project clean.
    void noOpOrderAndUnsetIdWritesLeaveProjectClean() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        QVERIFY(stressId >= 0);
        pm.markClean();
        // A new stress is appended, so moving it to the last position leaves the order unchanged.
        QVERIFY(pm.moveStress(stressId, pm.stressData().getStressCount() - 1));
        QVERIFY(!pm.isDirty());

        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        Model::WellDefinition unsetId = *pm.wellData().getWell(wellId);
        unsetId.setId(0);
        pm.markClean();
        QVERIFY(pm.updateWell(wellId, unsetId));
        QVERIFY(!pm.isDirty());
    }

    // Adding an output time that is already listed changes nothing, so the project stays clean.
    void duplicateOutputTimeLeavesProjectClean() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));
        QVERIFY(pm.addOutputTime(10.0));
        pm.markClean();
        QVERIFY(pm.addOutputTime(10.0));
        QVERIFY(!pm.isDirty());
        QCOMPARE(pm.timeStepData().outputTimes().size(), size_t{1});
    }

    // Every write method that takes an id or index refuses an unknown one: false, and the project stays clean.
    void writeMethodsRefuseUnknownIds() {
        auto& pm = Module::ProjectManager::instance();
        constexpr int unknown = 999;
        Model::WellDefinition well;
        well.setName("Observation");
        Model::BoundaryCondition bc("Head", Model::BCType::Head);
        bc.getFlowBC().setConstantValue(100.0);
        pm.newProject();
        QVERIFY(!pm.updateWell(unknown, well));
        QVERIFY(!pm.isDirty());
        pm.newProject();
        QVERIFY(!pm.removeWell(unknown));
        QVERIFY(!pm.isDirty());
        pm.newProject();
        QVERIFY(!pm.removeHardDataPoint(unknown));
        QVERIFY(!pm.isDirty());
        pm.newProject();
        QVERIFY(!pm.moveStress(unknown, 0));
        QVERIFY(!pm.isDirty());
        pm.newProject();
        QVERIFY(!pm.updateBC(unknown, bc));
        QVERIFY(!pm.isDirty());
    }

    // Writing back stored values is accepted and leaves the project clean.
    void writesOfStoredValuesLeaveProjectClean() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.updateModelSettings(pm.modelSettings()));
        QVERIFY(!pm.isDirty());
        const auto steps = pm.timeStepData();
        QVERIFY(pm.updateTimeStepSettings(steps.initialTimeStep(), steps.maximumTimeStep(),
                                          steps.timeStepMultiplier(), steps.totalSimulationTime(),
                                          steps.reductionFactor(), nullptr));
        QVERIFY(!pm.isDirty());
        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        pm.markClean();
        const auto stored = *pm.wellData().getWell(wellId);
        QVERIFY(pm.updateWell(wellId, stored));
        QVERIFY(!pm.isDirty());
    }

    // Bug fix: a BC write-back of the stored value must not dirty the project or emit bcsChanged, as updateWell does.
    void writingBackStoredBCLeavesProjectCleanAndSilent() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int bc = pm.addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QVERIFY(bc > 0);
        pm.markClean();
        QSignalSpy spy(&pm.bcData(), &Model::BoundaryConditionData::bcsChanged);
        const auto stored = *pm.bcData().getBC(bc);
        QVERIFY(pm.updateBC(bc, stored));
        QVERIFY(!pm.isDirty());
        QCOMPARE(spy.count(), 0);
    }

    // #283: adding and editing a BC are undoable, restore the BC under its own id, and redo re-applies them.
    void addBC_undoRedoRestoresTheBCAndTracksDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        pm.markClean();
        auto* stack = pm.undoStack();
        QSignalSpy spy(&pm.bcData(), &Model::BoundaryConditionData::bcsChanged);

        const int bc = pm.addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QVERIFY(bc > 0);
        QCOMPARE(stack->count(), 1);
        QVERIFY(pm.isDirty());

        stack->undo();
        QVERIFY(pm.bcData().getBC(bc) == nullptr);
        QVERIFY(!pm.isDirty());
        QVERIFY(spy.count() >= 2);

        stack->redo();
        QVERIFY(pm.bcData().getBC(bc) != nullptr);
        QCOMPARE(pm.bcData().getBC(bc)->getName(), std::string("h"));
        QVERIFY(pm.isDirty());
    }

    void updateBC_undoRedoRestoresTheDefinitionAndTracksDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int bc = pm.addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        pm.markClean();
        auto* stack = pm.undoStack();
        const int before = stack->count();

        Model::BoundaryCondition renamed("renamed", Model::BCType::Head);
        QVERIFY(pm.updateBC(bc, renamed));
        QCOMPARE(stack->count(), before + 1);
        QVERIFY(pm.isDirty());
        QCOMPARE(pm.bcData().getBC(bc)->getName(), std::string("renamed"));

        stack->undo();
        QCOMPARE(pm.bcData().getBC(bc)->getName(), std::string("h"));
        QVERIFY(!pm.isDirty());

        stack->redo();
        QCOMPARE(pm.bcData().getBC(bc)->getName(), std::string("renamed"));
        QVERIFY(pm.isDirty());
    }

    // #283: a BC undo that cannot apply is dropped and the project stays Dirty, as for materials.
    void bcCommand_failedUndoKeepsProjectDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        pm.markClean();
        const int bc = pm.addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QVERIFY(pm.bcData().removeBC(bc)); // behind the command's back
        pm.undoStack()->undo();
        QVERIFY(pm.isDirty());
    }

    // A stale RemoveBCCommand::undo must not duplicate a BC that is already present under its id, like
    // AddBCCommand::redo (reinsertBC) and RemoveMaterialCommand::undo.
    void removeBC_staleUndoDoesNotDuplicateAndStaysDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int bc = pm.addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QVERIFY(pm.removeBC(bc));
        pm.undoStack()->setClean(); // after the remove, so the undo below leaves the clean point
        auto copy = Model::BoundaryCondition("h", Model::BCType::Head);
        copy.setId(bc);
        pm.bcData().directAddBC(copy); // behind the command's back
        pm.undoStack()->undo();
        QCOMPARE(pm.bcData().getAllBCs().size(), size_t(1));
        QVERIFY(pm.isDirty());
    }

    // #283: undoing an added BC after assigning it leaves no node pointing at it. The undo stack, not AddBCCommand,
    // undoes the assignment first; this test guards the pair's result, not that ordering alone.
    void addBC_assignThenUndoBothLeavesNoAssignment() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        const auto& nodes = pm.stressData().getStress(stressId)->nodeBCAssignments;
        const int bc = pm.addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QCOMPARE(pm.assignBCToNodes(bc, {3}), Module::BCEditResult::Changed);

        pm.undoStack()->undo(); // the assignment
        pm.undoStack()->undo(); // the add
        QVERIFY(nodes.empty());
        QVERIFY(!pm.bcData().getBC(bc));

        pm.undoStack()->redo();
        pm.undoStack()->redo();
        QCOMPARE(nodes, (std::map<long, int>{{3, bc}}));
    }

    // #283: adding, editing, removing and importing hard data are undoable; undo returns the project to clean and
    // emits hardDataChanged so the panel refreshes.
    void hardDataEdits_undoRedoRestoreThePointsAndTrackDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        pm.markClean();
        auto* stack = pm.undoStack();
        QSignalSpy spy(&pm.hardData(), &Model::HardData::hardDataChanged);
        Model::HardDataPoint point;
        point.x = 1.0;

        const int index = pm.addHardDataPoint(point);
        QCOMPARE(index, 0);
        QCOMPARE(stack->count(), 1);
        QVERIFY(pm.isDirty());
        stack->undo();
        QCOMPARE(pm.hardData().count(), 0);
        QVERIFY(!pm.isDirty());
        QVERIFY(spy.count() >= 2);
        stack->redo();
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 1.0);
        QVERIFY(pm.isDirty());

        pm.markClean();
        Model::HardDataPoint moved = point;
        moved.x = 2.0;
        QVERIFY(pm.updateHardDataPoint(0, moved));
        QCOMPARE(stack->count(), 2);
        stack->undo();
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 1.0);
        QVERIFY(!pm.isDirty());
        stack->redo();
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 2.0);

        pm.markClean();
        QVERIFY(pm.removeHardDataPoint(0));
        QCOMPARE(stack->count(), 3);
        QCOMPARE(pm.hardData().count(), 0);
        stack->undo();
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 2.0);
        QVERIFY(!pm.isDirty());

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = dir.filePath("hard.csv").toStdString();
        {
            std::ofstream file(path);
            file << "X,Y,Z\n7,0,0\n8,0,0\n";
        }
        pm.markClean();
        std::string error;
        QVERIFY2(pm.importHardDataFromCSV(path, error), error.c_str());
        QCOMPARE(pm.hardData().count(), 2);
        QCOMPARE(stack->count(), 3); // replaces the undone removal's redo
        stack->undo();
        QCOMPARE(pm.hardData().count(), 1);
        QCOMPARE(pm.hardData().getDataPoint(0)->x, 2.0);
        QVERIFY(!pm.isDirty());
    }

    // Importing the points already in the project changes nothing, so it must not push an undo step or mark Dirty.
    void importIdenticalHardDataIsNoOp() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint point;
        point.x = 1.0;
        QCOMPARE(pm.addHardDataPoint(point), 0);
        pm.markClean();
        auto* stack = pm.undoStack();
        const int before = stack->count();

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::string path = dir.filePath("same.csv").toStdString();
        {
            std::ofstream file(path);
            file << "X,Y,Z\n1,0,0\n";
        }
        std::string error;
        QVERIFY2(pm.importHardDataFromCSV(path, error), error.c_str());
        QCOMPARE(pm.hardData().count(), 1);
        QCOMPARE(stack->count(), before);
        QVERIFY(!pm.isDirty());
    }

    // #283: adding and editing a well are undoable; redo restores the well under its own id, and undo emits
    // wellsChanged so the well list refreshes.
    void wellEdits_undoRedoRestoreTheWellAndTrackDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        pm.markClean();
        auto* stack = pm.undoStack();
        QSignalSpy spy(&pm.wellData(), &Model::WellData::wellsChanged);
        Model::WellDefinition well;
        well.setName("W1");

        const int id = pm.addWell(well);
        QVERIFY(id > 0);
        QCOMPARE(stack->count(), 1);
        QVERIFY(pm.isDirty());
        stack->undo();
        QVERIFY(!pm.wellData().getWell(id));
        QVERIFY(!pm.isDirty());
        QVERIFY(spy.count() >= 2);
        stack->redo();
        QVERIFY(pm.wellData().getWell(id));
        QCOMPARE(pm.wellData().getWell(id)->name(), std::string("W1"));
        QVERIFY(pm.isDirty());

        pm.markClean();
        Model::WellDefinition renamed = *pm.wellData().getWell(id);
        renamed.setName("W2");
        QVERIFY(pm.updateWell(id, renamed));
        QCOMPARE(stack->count(), 2);
        stack->undo();
        QCOMPARE(pm.wellData().getWell(id)->name(), std::string("W1"));
        QVERIFY(!pm.isDirty());
        stack->redo();
        QCOMPARE(pm.wellData().getWell(id)->name(), std::string("W2"));

        stack->undo();
        stack->undo();
        QVERIFY(pm.addWell(well) > id); // an undone well's id is not reused
    }

    // Time-stepping and output-control edits are undoable; undo and redo announce settingsRestoredByHistory for the panels,
    // the edit itself does not (its caller refreshes).
    void timeStepEdits_undoRedoRestoreTheValuesAndTrackDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        pm.markClean();
        auto* stack = pm.undoStack();
        QSignalSpy spy(&pm, &Module::ProjectManager::settingsRestoredByHistory);
        const double initialTotal = pm.timeStepData().totalSimulationTime();

        QVERIFY(pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));
        QVERIFY(pm.setOutputControl(Model::TimeStepData::OutputMode::UserSpecified, 10.0));
        QVERIFY(pm.addOutputTime(10.0));
        QVERIFY(pm.addOutputTime(20.0));
        QVERIFY(pm.removeOutputTime(0));
        QVERIFY(pm.replaceOutputTimes({30.0, 40.0}));
        QCOMPARE(stack->count(), 6);
        QCOMPARE(spy.count(), 0);
        QVERIFY(pm.isDirty());

        stack->undo(); // replace
        QCOMPARE(pm.timeStepData().outputTimes(), std::vector<double>{20.0});
        QCOMPARE(spy.count(), 1);
        stack->undo(); // remove
        QCOMPARE(pm.timeStepData().outputTimes(), (std::vector<double>{10.0, 20.0}));
        stack->undo(); // add 20
        stack->undo(); // add 10
        QVERIFY(pm.timeStepData().outputTimes().empty());
        stack->undo(); // output control
        QVERIFY(pm.timeStepData().outputMode() != Model::TimeStepData::OutputMode::UserSpecified);
        stack->undo(); // time steps
        QCOMPARE(pm.timeStepData().totalSimulationTime(), initialTotal);
        QVERIFY(!pm.isDirty());

        while (stack->canRedo()) stack->redo();
        QCOMPARE(pm.timeStepData().totalSimulationTime(), 100.0);
        QCOMPARE(pm.timeStepData().outputMode(), Model::TimeStepData::OutputMode::UserSpecified);
        QCOMPARE(pm.timeStepData().outputTimes(), (std::vector<double>{30.0, 40.0}));
        QVERIFY(pm.isDirty());
        QCOMPARE(spy.count(), 12);
    }

    // A model-settings edit is undoable, and undo puts back the cell values that follow the model type.
    void modelSettingsEdit_undoRedoRestoresTheSettingsAndTracksDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        pm.markClean();
        auto* stack = pm.undoStack();
        QSignalSpy spy(&pm, &Module::ProjectManager::settingsRestoredByHistory);
        const auto before = pm.modelSettings();
        auto changed = before;
        changed.setMaxIterations(before.maxIterations() + 1);

        QVERIFY(pm.updateModelSettings(changed));
        QCOMPARE(stack->count(), 1);
        QCOMPARE(spy.count(), 0);
        stack->undo();
        QVERIFY(pm.modelSettings() == before);
        QVERIFY(!pm.isDirty());
        QCOMPARE(spy.count(), 1);
        stack->redo();
        QVERIFY(pm.modelSettings() == changed);
        QVERIFY(pm.isDirty());
    }

    // #283 review: undoing the switch to Inverse puts back the inherited cell value that followed the model type.
    void modelSettingsEdit_undoRestoresCellValuesThatFollowTheModelType() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        constexpr auto kxProperty = Model::HydroProperty::Kx;
        Model::MaterialDefinition sand(0, "Sand");
        sand.setHomogeneous(false);
        sand.setProperty(kxProperty, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                        1.0, 1.0, 1.0, kxProperty));
        sand.setPropertyEstimation(kxProperty, true); // only an estimated property reads its mean in an inverse run
        const int sandId = pm.addMaterial(sand);
        QVERIFY(pm.materialData().setCachedRandomFields({{sandId, kxProperty, {0.1, 0.2}}}));
        QVERIFY(pm.assignMaterialToCells({0, 1}, sandId));
        const double forward = kx(pm, 0);

        auto inverse = pm.modelSettings();
        inverse.setModelType(Model::ModelSettings::ModelType::Inverse);
        QVERIFY(pm.updateModelSettings(inverse));
        const double estimated = kx(pm, 0);
        QVERIFY(estimated != forward); // the switch changed the inherited value, so undo has something to restore

        pm.undoStack()->undo();
        QCOMPARE(kx(pm, 0), forward);
        pm.undoStack()->redo();
        QCOMPARE(kx(pm, 0), estimated);
    }

    // Pins that the inverse-model switch and its undo leave the project clean: its cell writes must not mark Dirty.
    void modelTypeSwitch_undoRestoresCleanState() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        pm.markClean();
        auto inverse = pm.modelSettings();
        inverse.setModelType(Model::ModelSettings::ModelType::Inverse);
        QVERIFY(pm.updateModelSettings(inverse));
        QVERIFY(pm.isDirty());
        pm.undoStack()->undo();
        QVERIFY(!pm.isDirty());
    }

    // Pins that an explicit cell value survives the inverse-model switch and its undo and redo, while inherited
    // cells follow the model type.
    void explicitCellOverrideSurvivesModelTypeSwitch() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        constexpr auto kxProperty = Model::HydroProperty::Kx;
        Model::MaterialDefinition sand(0, "Sand");
        sand.setHomogeneous(false);
        sand.setProperty(kxProperty, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                        1.0, 1.0, 1.0, kxProperty));
        sand.setPropertyEstimation(kxProperty, true);
        const int sandId = pm.addMaterial(sand);
        QVERIFY(pm.materialData().setCachedRandomFields({{sandId, kxProperty, {0.1, 0.2}}}));
        QVERIFY(pm.assignMaterialToCells({0, 1}, sandId));
        CellEdit::setProperty(pm, 0, kxProperty, 7.0);
        const double inherited = kx(pm, 1);

        auto inverse = pm.modelSettings();
        inverse.setModelType(Model::ModelSettings::ModelType::Inverse);
        QVERIFY(pm.updateModelSettings(inverse));
        QCOMPARE(kx(pm, 0), 7.0);
        QVERIFY(kx(pm, 1) != inherited);

        pm.undoStack()->undo();
        QCOMPARE(kx(pm, 0), 7.0);
        QCOMPARE(kx(pm, 1), inherited);
        pm.undoStack()->redo();
        QCOMPARE(kx(pm, 0), 7.0);
    }

    // Moving a stress is undoable: undo puts it back in its old place.
    void moveStress_undoRedoRestoresTheOrderAndTracksDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int first = pm.addStress(Model::Stress());
        const int second = pm.addStress(Model::Stress());
        QVERIFY(first >= 0 && second >= 0);
        pm.markClean();
        auto* stack = pm.undoStack();
        const auto order = [&] {
            std::vector<int> ids;
            for (const auto& stress : pm.stressData().getAllStresses()) ids.push_back(stress.id);
            return ids;
        };
        const auto original = order();

        QVERIFY(pm.moveStress(second, 0));
        QCOMPARE(stack->count(), 1);
        QVERIFY(pm.isDirty());
        const auto moved = order();
        QVERIFY(moved != original);
        stack->undo();
        QCOMPARE(order(), original);
        QVERIFY(!pm.isDirty());
        stack->redo();
        QCOMPARE(order(), moved);
        QVERIFY(pm.isDirty());
    }

    // Bug fix: a hard-data write-back of the stored point must not dirty the project or emit hardDataChanged.
    void writingBackStoredHardDataPointLeavesProjectCleanAndSilent() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint point;
        point.x = 1.0;
        point.y = 2.0;
        point.z = 3.0;
        const int id = pm.addHardDataPoint(point);
        QVERIFY(id >= 0);
        pm.markClean();
        QSignalSpy spy(&pm.hardData(), &Model::HardData::hardDataChanged);
        QVERIFY(pm.updateHardDataPoint(id, point));
        QVERIFY(!pm.isDirty());
        QCOMPARE(spy.count(), 0);
    }

    // Writing back the stored value through setOutputControl, replaceOutputTimes and updateStress leaves the project clean and pushes no undo command.
    void storedValueWriteBacksLeaveProjectClean() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));
        QVERIFY(pm.setOutputControl(Model::TimeStepData::OutputMode::Interval, 10.0));
        QVERIFY(pm.replaceOutputTimes({20.0, 30.0}));
        const int stressId = pm.addStress(Model::Stress());
        QVERIFY(stressId >= 0);
        const Model::Stress storedStress = *pm.stressData().getStress(stressId);
        pm.markClean();
        const int undoCount = pm.undoStack()->count();

        struct Writer {
            const char* name;
            std::function<bool()> write;
        };
        const std::vector<Writer> writers = {
            {"setOutputControl", [&] { return pm.setOutputControl(Model::TimeStepData::OutputMode::Interval, 10.0); }},
            {"replaceOutputTimes", [&] { return pm.replaceOutputTimes({20.0, 30.0}); }},
            {"updateStress", [&] { return pm.updateStress(stressId, storedStress); }},
        };
        for (const auto& writer : writers) {
            QVERIFY2(writer.write(), writer.name);
            QVERIFY2(!pm.isDirty(), writer.name);
            QCOMPARE(pm.undoStack()->count(), undoCount);
        }
    }

    // Loading stays tolerant: an old file is repaired or opened so the user can correct it; only corrupt settings are refused.
    void loadProject_toleratesLegacySettingsAndTimeSteps() {
        auto& pm = Module::ProjectManager::instance();
        QTemporaryDir directory;
        QVERIFY(directory.isValid());

        pm.newProject();
        const_cast<Model::ModelSettings&>(pm.modelSettings()).setMaxIterations(1); // old builds allowed 1 and exported 2
        const auto legacySettings = directory.filePath("legacy-settings.vsp");
        QVERIFY(Module::saveProjectFile(legacySettings, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(legacySettings).ok());
        QCOMPARE(pm.modelSettings().maxIterations(), 2);

        pm.newProject();
        pm.timeStepData().setTimeStepMultiplier(50.0); // the Settings panel shows the message, Run refuses
        const auto steps = directory.filePath("legacy-steps.vsp");
        QVERIFY(Module::saveProjectFile(steps, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(steps).ok());
        QCOMPARE(pm.timeStepData().timeStepMultiplier(), 50.0);

        pm.newProject();
        const_cast<Model::ModelSettings&>(pm.modelSettings()).setHeadTolerance(0.0); // corrupt, not legacy
        const auto corrupt = directory.filePath("corrupt-settings.vsp");
        QVERIFY(Module::saveProjectFile(corrupt, {}).ok());
        QVERIFY(!Module::loadProjectFile(corrupt).ok());
    }

    // Only the old builds' value 1 is repaired; a zero or negative iteration count is corrupt and refused on load.
    void loadProject_refusesNonpositiveIterationCount() {
        auto& pm = Module::ProjectManager::instance();
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        for (const int count : {0, -7}) {
            pm.newProject();
            const_cast<Model::ModelSettings&>(pm.modelSettings()).setMaxIterations(count);
            const auto path = directory.filePath(QStringLiteral("iterations-%1.vsp").arg(count));
            QVERIFY(Module::saveProjectFile(path, {}).ok());
            pm.newProject();
            QVERIFY(!Module::loadProjectFile(path).ok());
        }
    }

    // The solver needs itermx >= 2, so an export of invalid settings fails instead of writing it.
    void exportSimulationFile_refusesInvalidSettings() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Model::ModelSettings settings;
        settings.setMaxIterations(1);
        std::string error;
        QVERIFY(!settings.exportSimulationFile(directory.filePath("simulation.dat").toStdString(), error));
        QVERIFY(!error.empty());
    }

    void wellAssignmentInStressEditorCanBeUndone() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        pm.markClean();

        Model::Stress edited = *pm.stressData().getStress(stressId);
        Model::WellStressAssignment assignment;
        assignment.setMonitoring(true);
        edited.assignWell(wellId, assignment);
        pm.updateStress(stressId, edited);
        QVERIFY(pm.stressData().getStress(stressId)->hasWell(wellId));
        QVERIFY(pm.undoStack()->canUndo());
        pm.undoStack()->undo();
        QVERIFY(!pm.stressData().getStress(stressId)->hasWell(wellId));
        QVERIFY(!pm.isDirty());
        pm.undoStack()->redo();
        QVERIFY(pm.stressData().getStress(stressId)->hasWell(wellId));
    }

    void directWellAssignmentAndRemovalCanBeUndone() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.addStress(Model::Stress());
        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        Model::WellStressAssignment assignment;
        assignment.setMonitoring(true);
        pm.assignWellToStress(stressId, wellId, assignment);
        pm.removeWellFromStress(stressId, wellId);
        QVERIFY(!pm.getWellAssignment(stressId, wellId));
        pm.undoStack()->undo();
        QVERIFY(pm.getWellAssignment(stressId, wellId));
        pm.undoStack()->undo();
        QVERIFY(!pm.getWellAssignment(stressId, wellId));
        pm.undoStack()->redo();
        QVERIFY(pm.getWellAssignment(stressId, wellId));
        pm.undoStack()->redo();
        QVERIFY(!pm.getWellAssignment(stressId, wellId));
    }

    // The base-grid limit of createNewGrid and load also applies here, else the grid saves and cannot reopen.
    void variableGridOverTheCellLimit_isRefused() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(!pm.createVariableGrid(std::vector<double>(101, 1.0), std::vector<double>(100, 1.0),
                                       std::vector<double>(100, 1.0)));
        QVERIFY(!pm.gridData().isValid());
        QVERIFY(pm.createVariableGrid(std::vector<double>(100, 1.0), std::vector<double>(100, 1.0),
                                      std::vector<double>(100, 1.0)));
    }

    void nodeExportPreservesDistinctCoordinates() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({100000003.9, 0.2}, {1.0}, {1.0}));
        QTemporaryDir dir;
        std::string error;
        QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
        QFile file(dir.path() + "/node.dat");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QTextStream stream(&file);
        double id, x, previous, last, other;
        stream >> id >> x >> other >> other >> other >> other >> other;
        previous = x;
        stream >> id >> x >> other >> other >> other >> other >> other;
        stream >> id >> last;
        QVERIFY(previous < last);
    }

    void refinedGridExportMatchesBoundaryNodes() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 2));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QCOMPARE(pm.assignBCToNodes(bc, {26}), Module::BCEditResult::Changed);
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        std::string error;
        QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
        QFile grid(dir.path() + "/grid.dat"), boundary(dir.path() + "/boundary.dat");
        QVERIFY(grid.open(QIODevice::ReadOnly));
        QVERIFY(boundary.open(QIODevice::ReadOnly));
        QTextStream g(&grid), b(&boundary);
        int cells, nodes, assignments, node, kode;
        g >> cells >> nodes;
        b >> assignments >> node >> kode;
        QCOMPARE(cells, 12);
        QCOMPARE(nodes, 36);
        QCOMPARE(kode, 1);
        QCOMPARE(assignments, 1);
        QVERIFY(node > 0 && node <= nodes);
        QCOMPARE(node, 36);
    }

    // The solver applies a concentration only where boundary.dat's second flag (kodec) is 1, and a
    // concentration flux only where it is 0 (bc.dat column 4). Writing 0 everywhere ignored every transport BC.
    void exportedTransportBoundaryFlags() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 2));
        Model::BoundaryCondition headConc("hc", Model::BCType::HeadConc), concFlux("cf", Model::BCType::ConcFlux),
            head("h", Model::BCType::Head), flux("f", Model::BCType::Flux);
        headConc.getFlowBC().setConstantValue(100.0);
        flux.getFlowBC().setConstantValue(5.0);
        headConc.getTransportBC().setConstantValue(7.0);
        concFlux.getTransportBC().setConstantValue(3.0);
        const int hcId = pm.bcData().addBC(headConc), cfId = pm.bcData().addBC(concFlux), hId = pm.bcData().addBC(head);
        QCOMPARE(pm.assignBCToNodes(hcId, {24}), Module::BCEditResult::Changed);
        QCOMPARE(pm.assignBCToNodes(cfId, {25}), Module::BCEditResult::Changed);
        QCOMPARE(pm.assignBCToNodes(hId, {26}), Module::BCEditResult::Changed);
        QCOMPARE(pm.assignBCToNodes(pm.bcData().addBC(flux), {23}), Module::BCEditResult::Changed);
        Model::BoundaryCondition fluxConc("fc", Model::BCType::FluxConc);
        fluxConc.getFlowBC().setConstantValue(4.0);
        fluxConc.getTransportBC().setConstantValue(9.0);
        QCOMPARE(pm.assignBCToNodes(pm.bcData().addBC(fluxConc), {22}), Module::BCEditResult::Changed);
        // A new grid assigns every cell, so Simulation node numbers are grid ids + 1.
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        std::string error;
        QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
        const QDir d(dir.path());
        auto rows = [&](const char* name) {
            QStringList out;
            for (const auto& line : solverFile(d, name).trimmed().split('\n').mid(1)) out << QString(line.simplified());
            out.sort();
            return out;
        };
        // bc.dat columns: head, flux, concentration, concentration flux (input.f:965-988).
        // A specified flux is kode 0; kode -1 is a unit-gradient drainage face (3D_matrix.f:2939).
        QCOMPARE(rows("boundary.dat"), (QStringList{"23 0 1 0 0 0", "24 0 0 0 0 0", "25 1 1 0 0 0", "26 0 0 0 0 0", "27 1 0 0 0 0"}));
        QCOMPARE(rows("bc.dat"), (QStringList{"23 0 4 9 0", "24 0 5 0 0", "25 100 0 7 0", "26 0 0 0 3", "27 100 0 0 0"}));
    }

    // Builds a 3x3x3-node model (pumping well at node 14, observation well at node 1) and exports it.
    static QByteArray solverFile(const QDir& dir, const QString& name) {
        QFile file(dir.filePath(name));
        return file.open(QIODevice::ReadOnly) ? file.readAll().replace("\r\n", "\n") : QByteArray();
    }

    void failedExportPreservesExistingInput() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile existing(dir.filePath("vsaft3.con"));
        QVERIFY(existing.open(QIODevice::WriteOnly));
        QCOMPARE(existing.write("previous input"), qint64(14));
        existing.close();
        QVERIFY(QDir(dir.path()).mkdir("grid.dat"));
        std::string error;
        QVERIFY(!pm.exportSimulationFiles(dir.path().toStdString(), error));
        QVERIFY(!error.empty());
        QVERIFY(existing.open(QIODevice::ReadOnly));
        QCOMPARE(existing.readAll(), QByteArray("previous input"));
        QCOMPARE(QDir(dir.path()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).size(), 2);
        QVERIFY(!pm.exportSimulationFiles(dir.filePath("missing").toStdString(), error));
        QVERIFY(!error.empty());
    }

#ifdef Q_OS_WIN
    // Best-effort rollback: .scratch/spec-simulation-publication-and-material-policy.md, "Rollback is best effort".
    void failedPublicationLeavesTheOldInput() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile first(dir.filePath("bc.dat"));
        QVERIFY(first.open(QIODevice::WriteOnly));
        QCOMPARE(first.write("old boundary"), qint64(12));
        first.close();
        QFile blocked(dir.filePath("problem.dat"));
        QVERIFY(blocked.open(QIODevice::WriteOnly));
        QCOMPARE(blocked.write("old problem"), qint64(11));
        blocked.close();
        const HANDLE lock = CreateFileW(reinterpret_cast<LPCWSTR>(dir.filePath("problem.dat").utf16()),
                                        GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        QVERIFY(lock != INVALID_HANDLE_VALUE);
        std::string error;
        const bool exported = pm.exportSimulationFiles(dir.path().toStdString(), error);
        CloseHandle(lock);
        QVERIFY(!exported);
        QVERIFY(QString::fromStdString(error).contains("unchanged"));
        QVERIFY(first.open(QIODevice::ReadOnly));
        QCOMPARE(first.readAll(), QByteArray("old boundary"));
        QVERIFY(blocked.open(QIODevice::ReadOnly));
        QCOMPARE(blocked.readAll(), QByteArray("old problem"));
    }
#endif

    void exportExcludesNotUsedCells() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 1, 1));
        QVERIFY(pm.assignMaterialToCells({0, 1}, 0));
        pm.initialConditionData().setNodeHead(2, 77.0);
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QCOMPARE(pm.assignBCToNodes(bc, {0, 2}), Module::BCEditResult::Changed);

        for (const int x : {0, 2}) {
            Model::WellDefinition well;
            well.setName(x == 0 ? "Excluded" : "Retained");
            well.setX(x);
            Model::WellStressAssignment assignment;
            assignment.setActive(true);
            assignment.setMonitoring(true);
            assignment.setPumpingRates({{0.0, 1.0}});
            assignment.setMeasuredHeads({{0.0, 95.0}});
            pm.assignWellToStress(pm.stressData().getCurrentStressId(), pm.addWell(well), assignment);
        }

        for (const auto mode : {Model::ModelSettings::ModelType::Forward,
                                Model::ModelSettings::ModelType::Inverse}) {
            auto settings = pm.modelSettings();
            settings.setModelType(mode);
            pm.updateModelSettings(settings);
            QTemporaryDir dir;
            QVERIFY(dir.isValid());
            const QDir output(dir.path());
            std::string error;
            QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
            QCOMPARE(solverFile(output, "grid.dat"), QByteArray("1\n8\n"));
            QCOMPARE(solverFile(output, "element.dat").simplified(), QByteArray("1 1 2 6 5 3 4 8 7 1 0 1"));
            const auto nodes = solverFile(output, "node.dat").trimmed().split('\n');
            QCOMPARE(nodes.size(), 8);
            QCOMPARE(nodes.front().simplified(), QByteArray("1 2 0 0 77 0 0"));
            QCOMPARE(solverFile(output, "material.dat").split('\n').front(), QByteArray("1"));
            QCOMPARE(solverFile(output, "boundary.dat"), QByteArray("1\n1 1 0 0 0 0\n"));
            QCOMPARE(solverFile(output, "bc.dat").split('\n').front(), QByteArray("1"));
            QCOMPARE(solverFile(output, "obwell.dat"), QByteArray("1 1\n1 \"Retained\"\n"));
            const auto sources = solverFile(output, "sources.dat");
            QVERIFY(sources.startsWith("1\n0\n1\n1 "));
            QVERIFY(sources.contains("\"Retained\""));
            QVERIFY(!sources.contains("\"Excluded\""));
            if (mode == Model::ModelSettings::ModelType::Inverse)
                QCOMPARE(solverFile(output, "InvObs.dat"), QByteArray("1 1\n1 \"Retained\" 0 95 0 0 0\n"));
        }
        QVERIFY(pm.assignMaterialToCells({2}, 0));
        QTemporaryDir empty;
        QVERIFY(empty.isValid());
        std::string error;
        QVERIFY(!pm.exportSimulationFiles(empty.path().toStdString(), error));
        QVERIFY(QDir(empty.path()).isEmpty());
    }

    void exportMonitoringWellsAndMeasurementsByStress() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 1, 1));
        QVERIFY(pm.assignMaterialToCells({0, 1}, 0));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 2, 2, 2));

        const int firstStress = pm.stressData().getCurrentStressId();
        const int secondStress = pm.addStress(Model::Stress());
        pm.moveStress(secondStress, 0);
        const auto addWell = [&](const char* name, double x) {
            Model::WellDefinition well;
            well.setName(name);
            well.setX(x);
            return pm.addWell(well);
        };
        const int measured = addWell("Measured", 2.6);
        const int unmeasured = addWell("Unmeasured", 3.0);
        const int excluded = addWell("Excluded", 1.0);

        Model::WellStressAssignment monitoring;
        monitoring.setActive(true);
        monitoring.setMonitoring(true);
        pm.assignWellToStress(firstStress, unmeasured, monitoring);
        pm.assignWellToStress(secondStress, unmeasured, monitoring);

        monitoring.setMeasuredHeads({{0.0, 95.0}, {5.0, 90.0}});
        monitoring.setMeasuredFluxX({{5.0, 2.0}});
        monitoring.setMeasuredConcentrations({{5.0, 3.0}});
        pm.assignWellToStress(firstStress, measured, monitoring);
        pm.assignWellToStress(firstStress, excluded, monitoring);
        monitoring.setActive(false);
        pm.assignWellToStress(secondStress, measured, monitoring);

        auto settings = pm.modelSettings();
        settings.setModelType(Model::ModelSettings::ModelType::Inverse);
        settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlowTransientTransport);
        pm.updateModelSettings(settings);
        pm.timeStepData().setTotalSimulationTime(10.0);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        std::string error;
        QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
        const QDir output(dir.path());
        const auto nodes = solverFile(output, "node.dat").trimmed().split('\n');
        QCOMPARE(nodes.size(), 12);
        QCOMPARE(nodes[1].simplified().split(' ').mid(0, 4).join(' '), QByteArray("2 2.5 0 0"));
        QCOMPARE(nodes[2].simplified().split(' ').mid(0, 4).join(' '), QByteArray("3 3 0 0"));
        QCOMPARE(solverFile(output, "obwell.dat"),
                 QByteArray("1 1\n3 \"Unmeasured\"\n2 2\n2 \"Measured\"\n3 \"Unmeasured\"\n"));
        QCOMPARE(solverFile(output, "InvObs.dat"),
                 QByteArray("1 0\n2 2\n2 \"Measured\" 0 95 0 0 0 0\n2 \"Measured\" 5 90 2 0 0 3\n"));
    }

    void exportMaterialRowsMatchCellReferencesAndWarnings() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        auto& materials = pm.materialData();
        using Property = Model::HydroProperty;
        materials.getMaterial(1)->setProperty(Property::SaturatedContent, 2.0);
        auto addMaterial = [&](int id, const char* name, double kx) {
            auto material = *materials.getMaterial(1);
            material.setProperty(Property::Kx, kx);
            material.setProperty(Property::SaturatedContent, 2.0);
            material.setId(id);
            material.setName(name);
            materials.getAllMaterials().push_back(material);
        };
        addMaterial(7, "Shared", 7.0);
        addMaterial(19, "Unused", 19.0);
        addMaterial(7, "Duplicate", 70.0);
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        QVERIFY(pm.assignMaterialToCells({1, 3}, 7));

        for (bool inverse : {false, true}) {
            auto settings = pm.modelSettings();
            settings.setModelType(inverse ? Model::ModelSettings::ModelType::Inverse
                                          : Model::ModelSettings::ModelType::Forward);
            pm.updateModelSettings(settings);
            const auto warnings = Module::assessSimulationInput(pm).advisory;
            QCOMPARE(warnings.size(), inverse ? 3 : 5);
            QVERIFY(warnings[0].startsWith(QStringLiteral("Material \"Material1\"")));
            QVERIFY(warnings[1].startsWith(QStringLiteral("Material \"Shared\"")));
            if (!inverse) QVERIFY(warnings[2].startsWith(QStringLiteral("Material \"Unused\"")));
            if (!inverse) QVERIFY(warnings[3].startsWith(QStringLiteral("Material \"Duplicate\"")));
            QVERIFY(warnings.back().startsWith(QStringLiteral("The first Stress has 0 boundary-condition Nodes.")));
            QTemporaryDir dir;
            QVERIFY(dir.isValid());
            std::string error;
            QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
            const QDir output(dir.path());
            const auto elements = solverFile(output, "element.dat").trimmed().split('\n');
            const auto rows = solverFile(output, "material.dat").split('\n');
            QCOMPARE(elements.size(), 3);
            QCOMPARE(rows.front(), inverse ? QByteArray("3") : QByteArray("4"));
            const QList<int> expectedRows = inverse ? QList<int>{1, 2, 3} : QList<int>{2, 1, 2};
            for (qsizetype index = 0; index < elements.size(); ++index) {
                const auto fields = elements[index].simplified().split(' ');
                QCOMPARE(fields.size(), 12);
                const int row = fields[9].toInt();
                QCOMPARE(row, expectedRows[index]);
                const double kx = rows[row].simplified().split(' ').front().toDouble();
                QCOMPARE(kx, index == 1 ? materials.getMaterial(1)->getPropertyValue(Property::Kx) : 7.0);
            }
            if (!inverse) QCOMPARE(rows[3].simplified().split(' ').front().toDouble(), 19.0);
            if (!inverse) QCOMPARE(rows[4].simplified().split(' ').front().toDouble(), 70.0);
        }
    }

    void exportBoundaryRecordsMatchFirstStressAndWarnings() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        const int firstStress = pm.stressData().getCurrentStressId();
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QCOMPARE(pm.assignBCToNodes(bc, {0, 1, 2}), Module::BCEditResult::Changed);
        const int secondStress = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(secondStress);
        QCOMPARE(pm.assignBCToNodes(bc, {4}), Module::BCEditResult::Changed);

        for (const int expectedCount : {2, 3}) {
            if (expectedCount == 3) {
                pm.stressData().setCurrentStress(firstStress);
                QCOMPARE(pm.assignBCToNodes(bc, {5}), Module::BCEditResult::Changed);
                pm.stressData().setCurrentStress(secondStress);
            }
            const auto warnings = Module::assessSimulationInput(pm).advisory.filter(QStringLiteral("boundary-condition Nodes"));
            QCOMPARE(warnings.size(), expectedCount == 2 ? 1 : 0);
            if (expectedCount == 2) QVERIFY(warnings.front().contains(QStringLiteral("2 boundary-condition Nodes")));
            QTemporaryDir dir;
            QVERIFY(dir.isValid());
            std::string error;
            QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
            const QDir output(dir.path());
            const auto nodes = solverFile(output, "node.dat").trimmed().split('\n');
            QCOMPARE(nodes.size(), 8);
            QCOMPARE(nodes[0].simplified().split(' ').mid(0, 4).join(' '), QByteArray("1 1 0 0"));
            QCOMPARE(nodes[1].simplified().split(' ').mid(0, 4).join(' '), QByteArray("2 2 0 0"));
            QCOMPARE(nodes[3].simplified().split(' ').mid(0, 4).join(' '), QByteArray("4 2 1 0"));
            const auto boundary = solverFile(output, "boundary.dat").trimmed().split('\n');
            const auto values = solverFile(output, "bc.dat").trimmed().split('\n');
            QCOMPARE(boundary.size(), expectedCount + 1);
            QCOMPARE(values.size(), expectedCount + 1);
            QCOMPARE(boundary.front(), QByteArray::number(expectedCount));
            QCOMPARE(values.front(), boundary.front());
            QList<int> exportedNodes;
            for (int index = 1; index <= expectedCount; ++index) {
                const auto node = boundary[index].split(' ').front();
                QCOMPARE(values[index].split(' ').front(), node);
                exportedNodes.append(node.toInt());
            }
            std::ranges::sort(exportedNodes);
            const QList<int> expectedNodes = expectedCount == 2 ? QList<int>{1, 2} : QList<int>{1, 2, 4};
            QCOMPARE(exportedNodes, expectedNodes);
        }
    }

    static void exportSolverCase(const Model::ModelSettings::SimulationType simulation,
                                 const Model::ModelSettings::ModelType model, const int stresses,
                                 const QTemporaryDir& dir) {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 2));
        Model::BoundaryCondition head("h", Model::BCType::Head);
        head.getFlowBC().setConstantValue(100.0);  // matches the default initial head
        const int bc = pm.bcData().addBC(head);
        QCOMPARE(pm.assignBCToNodes(bc, {24, 25, 26}), Module::BCEditResult::Changed);  // the solver needs >= 3
        // The solver requires saturated water content <= porosity + 0.1; the defaults (0.45, 0.3) break that.
        for (auto& material : pm.materialData().getAllMaterials())
            material.setProperty(Model::HydroProperty::Porosity, 0.45);

        Model::WellDefinition pumping, observation;
        pumping.setName("P");
        pumping.setX(1.0), pumping.setY(1.0), pumping.setZ(1.0);
        observation.setName("O");
        const int pumpId = pm.addWell(pumping), obsId = pm.addWell(observation);
        for (int i = 1; i < stresses; ++i) pm.addStress(Model::Stress());

        const bool inverse = model == Model::ModelSettings::ModelType::Inverse;
        for (int i = 0; i < stresses; ++i) {
            const int stressId = pm.stressData().getAllStresses()[i].id;
            Model::WellStressAssignment pump, watch;
            pump.setActive(true);
            pump.setPumpingRates({{0.0, 1e-4 * (1 + i)}, {5.0, 0.0}});
            watch.setActive(true);
            watch.setMonitoring(true);
            if (inverse) watch.setMeasuredHeads({{0.0, 95.0 + i}});  // steady state: one record per well at t = 0
            pm.assignWellToStress(stressId, pumpId, pump);
            pm.assignWellToStress(stressId, obsId, watch);
        }

        auto settings = pm.modelSettings();
        settings.setSimulationType(simulation);
        settings.setModelType(model);
        pm.updateModelSettings(settings);
        pm.timeStepData().setTotalSimulationTime(10.0);
        pm.timeStepData().setOutputTimes({5.0, 10.0});

        std::string error;
        QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());

        // Lets the real solver be run on each case: VSAFT_KEEP_EXPORT=<dir> keeps a copy per test.
        if (const auto keep = qEnvironmentVariable("VSAFT_KEEP_EXPORT"); !keep.isEmpty()) {
            const QDir target(keep + "/" + QTest::currentTestFunction());
            QVERIFY(QDir().mkpath(target.path()));
            for (const auto& name : QDir(dir.path()).entryList(QDir::Files))
                QVERIFY(QFile::copy(dir.filePath(name), target.filePath(name)));
        }
    }

    void exportSteadyStateForward() {
        QTemporaryDir dir;
        exportSolverCase(Model::ModelSettings::SimulationType::SteadyStateFlow,
                         Model::ModelSettings::ModelType::Forward, 1, dir);
        const QDir d(dir.path());
        QCOMPARE(solverFile(d, "node.dat").trimmed().split('\n').size(), 27);
        QCOMPARE(solverFile(d, "node.dat").trimmed().split('\n')[26].simplified(), QByteArray("27 2 2 2 100 0 0"));
        QCOMPARE(solverFile(d, "element.dat").trimmed().split('\n').size(), 8);
        // The solver takes W3 = z(node 4) - z(node 1) and W2 = y(node 5) - y(node 1): x-z face first, then y offset.
        QCOMPARE(solverFile(d, "element.dat").split('\n')[0].simplified(), QByteArray("1 1 2 11 10 4 5 14 13 1 0 1"));
        QCOMPARE(solverFile(d, "boundary.dat").trimmed().split('\n')[1].simplified(), QByteArray("25 1 0 0 0 0"));
        QCOMPARE(solverFile(d, "bc.dat").trimmed().split('\n')[1].simplified(), QByteArray("25 100 0 0 0"));
        QVERIFY(solverFile(d, "sources.dat").startsWith("1\n0\n2\n14 0.0001 0 0 5 0 5 \"P\"\n14 0 0 5 10"));
        QCOMPARE(solverFile(d, "obwell.dat").trimmed().simplified(), QByteArray("1 1 1 \"O\""));
        QVERIFY(!QFile::exists(d.filePath("sle.con")));
    }

    void exportTransientForward() {
        QTemporaryDir dir;
        exportSolverCase(Model::ModelSettings::SimulationType::TransientFlow,
                         Model::ModelSettings::ModelType::Forward, 1, dir);
        const QDir d(dir.path());
        const auto time = solverFile(d, "time.dat");
        QVERIFY(time.contains("-2"));
        QVERIFY(time.contains("5") && time.contains("10"));
        QVERIFY(!QFile::exists(d.filePath("InvObs.dat")));
    }

    void exportInverseOneStress() {
        QTemporaryDir dir;
        exportSolverCase(Model::ModelSettings::SimulationType::SteadyStateFlow,
                         Model::ModelSettings::ModelType::Inverse, 1, dir);
        const QDir d(dir.path());
        QCOMPARE(solverFile(d, "InvObs.dat"), QByteArray("1 1\n1 \"O\" 0 95 0 0 0\n"));
    }

    void exportInverseMultiStress() {
        QTemporaryDir dir;
        exportSolverCase(Model::ModelSettings::SimulationType::SteadyStateFlow,
                         Model::ModelSettings::ModelType::Inverse, 3, dir);
        const QDir d(dir.path());
        const auto observations = solverFile(d, "InvObs.dat");
        QVERIFY(observations.contains("1 1\n"));
        QVERIFY(observations.contains("\n2 1\n"));
        QVERIFY(observations.contains("\n3 1\n1 \"O\" 0 97 0 0 0\n"));
        QCOMPARE(solverFile(d, "obwell.dat").trimmed().split('\n').size(), 6);  // 3 stresses x (header + 1 well)
        QVERIFY(solverFile(d, "sources.dat").startsWith("3\n0\n"));
    }

    void unchangedMaterialAssignmentPreservesRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int original = materialIdOf(pm, 0);
        Model::MaterialDefinition mat(0, "sand");
        const int other = pm.addMaterial(mat);
        QVERIFY(other > 0 && other != original);
        QVERIFY(pm.assignMaterialToCells({0}, original));
        pm.markClean();
        QVERIFY(pm.assignMaterialToCells({0}, other));
        pm.undoStack()->undo();
        QVERIFY(!pm.isDirty());
        QVERIFY(pm.undoStack()->canRedo());
        QVERIFY(pm.assignMaterialToCells({0}, original));
        QVERIFY(pm.undoStack()->canRedo());
        QVERIFY(!pm.isDirty());
        pm.gridData().setCellProperty(0, Model::HydroProperty::Kx, 123.0);
        QVERIFY(pm.assignMaterialToCells({0}, original));
        QVERIFY(!pm.undoStack()->canRedo());
        QVERIFY(kx(pm, 0) != 123.0);
    }

    void assignMaterialToRefinedLayers() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 2));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.assignMaterialToCells({0, 1}, id));
        QCOMPARE(materialIdOf(pm, 0), id);
        QCOMPARE(materialIdOf(pm, 1), id);
        pm.undoStack()->undo();
        QVERIFY(materialIdOf(pm, 1) != id);
        pm.undoStack()->redo();
        QCOMPARE(materialIdOf(pm, 1), id);
    }

    // #283: material add and update are undoable, so these expectations changed.
    void assignMaterial_undoRedoRestoreIdsAndProperties() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));

        Model::MaterialDefinition mat(0, "sand");
        mat.setProperty(Model::HydroProperty::Kx, 7.5e-4);
        mat.setProperty(Model::HydroProperty::Ky, 7.5e-4);
        mat.setProperty(Model::HydroProperty::Kz, 7.5e-4);
        const int id = pm.addMaterial(mat);
        QVERIFY(id > 0);

        const int idBefore = materialIdOf(pm, 0);
        QVERIFY(idBefore != id);
        const double before = kx(pm, 0);
        QVERIFY(before != 7.5e-4);

        QSignalSpy changed(&pm, &Module::ProjectManager::materialAssignmentsChanged);
        QVERIFY(pm.assignMaterialToCells({0, 1}, id));
        QCOMPARE(changed.count(), 1); // applied once on first push
        QCOMPARE(pm.undoStack()->count(), 2); // the add, then the assignment
        QCOMPARE(materialIdOf(pm, 0), id);
        QCOMPARE(kx(pm, 0), 7.5e-4);

        pm.undoStack()->undo();
        QCOMPARE(materialIdOf(pm, 0), idBefore);
        QCOMPARE(kx(pm, 0), before);
        QCOMPARE(kx(pm, 1), before);

        pm.undoStack()->redo();
        QCOMPARE(materialIdOf(pm, 0), id);
        QCOMPARE(materialIdOf(pm, 1), id);
        QCOMPARE(kx(pm, 0), 7.5e-4);
        QCOMPARE(kx(pm, 1), 7.5e-4);
        QCOMPARE(materialIdOf(pm, 2), idBefore); // untouched cell
    }

    void gridSpacing_undoRedoRestoresSpacingAndGrid() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const auto gridWidth = [&pm] {
            double b[6];
            pm.gridData().grid()->GetBounds(b);
            return b[1] - b[0];
        };
        const std::vector<double> wide{1.0, 3.0};

        QVERIFY(!GridAxisEdit::setSpacing(pm, 'X', {1.0}));        // wrong size
        QVERIFY(!GridAxisEdit::setSpacing(pm, 'X', {1.0, -1.0}));  // non-positive
        QVERIFY(!GridAxisEdit::setSpacing(pm, 'Q', wide));         // unknown direction
        QCOMPARE(pm.undoStack()->count(), 0);

        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', wide));
        QCOMPARE(pm.undoStack()->count(), 1);
        QCOMPARE(pm.gridData().xSpacing(), wide);
        QCOMPARE(gridWidth(), 4.0);

        pm.undoStack()->undo();
        QCOMPARE(pm.gridData().xSpacing(), (std::vector<double>{1.0, 1.0}));
        QCOMPARE(gridWidth(), 2.0);

        pm.undoStack()->redo();
        QCOMPARE(pm.gridData().xSpacing(), wide);
        QCOMPARE(gridWidth(), 4.0);
    }

    void applyAxisEdit_wholeApplyIsOneUndoStep() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        constexpr int layers = 51; // one refine command per layer would exceed kUndoLimit
        QVERIFY(pm.createNewGrid(layers, 1, 1, 1.0, 1.0, 1.0));
        const std::vector<double> original = pm.gridData().xSpacing();
        std::vector<double> wide(layers, 2.0);
        std::vector<unsigned char> levels(layers, 2);

        QVERIFY(!GridAxisEdit::apply(pm, 'X', wide, {2}));  // levels do not match the layers
        levels[0] = Module::ProjectManager::kMaxRefinementLevel + 1;
        QVERIFY(!GridAxisEdit::apply(pm, 'X', wide, levels)); // level out of range
        levels[0] = 2;
        QCOMPARE(pm.undoStack()->count(), 0);

        QSignalSpy changed(&pm, &Module::ProjectManager::gridChanged);
        QVERIFY(GridAxisEdit::apply(pm, 'X', wide, levels));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(pm.undoStack()->count(), 1);
        QCOMPARE(pm.gridData().getTotalCellsWithRefinement(), 2 * layers);
        QCOMPARE(pm.gridData().xSpacing(), wide);

        pm.undoStack()->undo();
        QCOMPARE(pm.gridData().getTotalCellsWithRefinement(), layers);
        QCOMPARE(pm.gridData().xSpacing(), original);
        QCOMPARE(int(pm.gridData().xRefinement()[0]), 0);
        QCOMPARE(int(pm.gridData().xRefinement()[layers - 1]), 0);

        pm.undoStack()->redo();
        QCOMPARE(pm.gridData().getTotalCellsWithRefinement(), 2 * layers);
        QCOMPARE(pm.gridData().xSpacing(), wide);
    }

    void gridChangeReportsSpacingOnlyAcrossUndoRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QSignalSpy changed(&pm, &Module::ProjectManager::gridChanged);
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0}));
        pm.undoStack()->undo();
        pm.undoStack()->redo();
        QCOMPARE(changed.count(), 3);
        for (const auto& arguments : changed) {
            QCOMPARE(arguments.size(), 1);
            QCOMPARE(arguments[0].toBool(), true);
        }
        changed.clear();
        QVERIFY(GridAxisEdit::apply(pm, 'X', {3.0, 1.0}, {1, 1}));
        pm.undoStack()->undo();
        pm.undoStack()->redo();
        QCOMPARE(changed.count(), 3);
        for (const auto& arguments : changed) {
            QCOMPARE(arguments.size(), 1);
            QCOMPARE(arguments[0].toBool(), true);
        }
        changed.clear();
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        pm.undoStack()->undo();
        pm.undoStack()->redo();
        QCOMPARE(changed.count(), 3);
        for (const auto& arguments : changed) {
            QCOMPARE(arguments.size(), 1);
            QCOMPARE(arguments[0].toBool(), false);
        }
    }

    void displayedAxisEdit_reportsRejectionsWithoutLosingRedo() {
        using Module::GridAxisEditStatus;
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        pm.markClean();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0}));
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->canRedo());

        QSignalSpy changed(&pm, &Module::ProjectManager::gridChanged);
        const auto removal = pm.applyDisplayedAxisEdit('X', {1.0, 1.0}, {1, 1});
        QCOMPARE(removal.status, GridAxisEditStatus::CannotRemoveRefinement);
        QCOMPARE(removal.row, 0);
        for (const int level : {-1, Module::ProjectManager::kMaxRefinementLevel + 1, 258}) {
            const auto invalid = pm.applyDisplayedAxisEdit('X', {1.0, 1.0}, {2, level});
            QCOMPARE(invalid.status, GridAxisEditStatus::InvalidSubdivision);
            QCOMPARE(invalid.row, 1);
        }
        const auto invalidSize = pm.applyDisplayedAxisEdit('X', {1.0, 0.0}, {2, 1});
        QCOMPARE(invalidSize.status, GridAxisEditStatus::InvalidSize);
        QCOMPARE(invalidSize.row, 1);
        QCOMPARE(pm.applyDisplayedAxisEdit('X', {1.0, 1.0}, {2, 1}).status, GridAxisEditStatus::Unchanged);
        QVERIFY(pm.undoStack()->canRedo());
        QVERIFY(!pm.isDirty());
        QCOMPARE(changed.count(), 0);

        const auto applied = pm.applyDisplayedAxisEdit('X', {3.0, 1.0}, {3, 1});
        QCOMPARE(applied.status, GridAxisEditStatus::Applied);
        QVERIFY(applied.spacingChanged);
        QVERIFY(applied.refinementChanged);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(pm.gridData().refinedNx(), 4);
        QCOMPARE(pm.gridData().xSpacing()[0], 3.0);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(pm.gridData().refinedNx(), 3);
        QCOMPARE(pm.gridData().xSpacing()[0], 1.0);
        QVERIFY(!pm.isDirty());
    }

    void gridBaseCellMap_matchesRefinedCells() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        pm.gridData().refineCellsInDirection('X', 0, 0, 2);
        QVERIFY(pm.rebuildGrid());
        const auto baseCellId = pm.gridData().baseCellMap();
        // Base cell 0 is split into two refined cells, base cell 1 is one refined cell.
        QCOMPARE(baseCellId(0), 0L);
        QCOMPARE(baseCellId(1), 0L);
        QCOMPARE(baseCellId(2), 1L);
    }

    void displayedAxisEdit_keepsLoadedSubdivisionAboveEditingLimit() {
        using Module::GridAxisEditStatus;
        auto& pm = Module::ProjectManager::instance();
        constexpr int legacyCount = Module::ProjectManager::kMaxRefinementLevel + 1;
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        pm.gridData().refineCellsInDirection('X', 0, 0, legacyCount);
        QVERIFY(pm.rebuildGrid());
        pm.gridData().resizeCellProperties(legacyCount + 1);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = dir.filePath("legacy.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        pm.newProject();
        QVERIFY(Module::loadProjectFile(path).ok());
        const auto storedSplits = pm.gridData().xRefinement();
        QCOMPARE(int(storedSplits[0]), legacyCount);

        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0}));
        QVERIFY(pm.undoStack()->undo());
        auto* originalMesh = pm.gridData().grid();
        const auto invalid = pm.applyDisplayedAxisEdit('X', {0.0, 1.0}, {legacyCount, legacyCount});
        QCOMPARE(invalid.status, GridAxisEditStatus::InvalidSubdivision);
        QCOMPARE(invalid.row, 1);
        const auto removal = pm.applyDisplayedAxisEdit('X', {0.0, 1.0}, {1, legacyCount});
        QCOMPARE(removal.status, GridAxisEditStatus::CannotRemoveRefinement);
        QCOMPARE(removal.row, 0);
        const auto badSpacing = pm.applyDisplayedAxisEdit('X', {0.0, 1.0}, {legacyCount, 1});
        QCOMPARE(badSpacing.status, GridAxisEditStatus::InvalidSize);
        QCOMPARE(badSpacing.row, 0);
        QCOMPARE(pm.applyDisplayedAxisEdit('X', {1.0, 1.0}, {legacyCount, 1}).status, GridAxisEditStatus::Unchanged);
        QCOMPARE(pm.gridData().xSpacing(), (std::vector<double>{1.0, 1.0}));
        QCOMPARE(pm.gridData().xRefinement(), storedSplits);
        QCOMPARE(pm.gridData().grid(), originalMesh);
        QVERIFY(pm.undoStack()->canRedo());

        const auto applied = pm.applyDisplayedAxisEdit('X', {3.0, 1.0}, {legacyCount, 1});
        QCOMPARE(applied.status, GridAxisEditStatus::Applied);
        QVERIFY(applied.spacingChanged);
        QVERIFY(!applied.refinementChanged);
        QCOMPARE(pm.gridData().xRefinement(), storedSplits);
        QCOMPARE(pm.gridData().grid()->GetPoint(legacyCount)[0], 3.0);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(pm.gridData().xSpacing()[0], 1.0);
        QCOMPARE(pm.gridData().xRefinement(), storedSplits);
        QCOMPARE(pm.undoStack()->index(), 0);
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(pm.gridData().xSpacing()[0], 3.0);
        QCOMPARE(pm.gridData().xRefinement(), storedSplits);
    }

    void unchangedGridEdits_neverTouchUndoHistoryOrDirty() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 1, 1));
        pm.markClean();
        const std::vector<double> original = pm.gridData().xSpacing();
        const std::vector<double> wide(3, 2.0);
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', wide));
        pm.undoStack()->undo(); // back at the saved state, the edit waits in redo
        QVERIFY(pm.undoStack()->canRedo());
        QVERIFY(!pm.isDirty());

        QSignalSpy changed(&pm, &Module::ProjectManager::gridChanged);
        const std::vector<unsigned char> noRefine(3, 1);
        QVERIFY(GridAxisEdit::apply(pm, 'X', original, noRefine)); // Apply on the unchanged table
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', original));
        QCOMPARE(changed.count(), 0);
        QVERIFY(pm.undoStack()->canRedo());
        QVERIFY(!pm.isDirty());

        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 1, 2));
        pm.undoStack()->undo();
        pm.undoStack()->redo();
        const int count = pm.undoStack()->count();
        changed.clear();
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 1, 2)); // already at level 2
        QCOMPARE(pm.undoStack()->count(), count);
        QCOMPARE(changed.count(), 0);
        pm.undoStack()->undo();
        QVERIFY(pm.undoStack()->canRedo());
    }

    void reapplyingExistingSubdivision_isNotAnEdit() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 1, 1));
        const std::vector<double> original = pm.gridData().xSpacing();
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0, 1.0}));
        pm.markClean();
        pm.undoStack()->undo(); // the spacing edit waits in redo; layer 0 is still split in two
        pm.markClean();
        QVERIFY(pm.undoStack()->canRedo());

        QSignalSpy changed(&pm, &Module::ProjectManager::gridChanged);
        QVERIFY(GridAxisEdit::apply(pm, 'X', original, {2, 1, 1})); // level 2 on the layer that is already split
        QCOMPARE(changed.count(), 0);
        QVERIFY(pm.undoStack()->canRedo());
        QVERIFY(!pm.isDirty());

        QVERIFY(GridAxisEdit::apply(pm, 'X', original, {3, 1, 1})); // a real level change still applies
        QCOMPARE(changed.count(), 1);
        QVERIFY(!pm.undoStack()->canRedo());
    }

    void gridEdit_notificationsSeeCommittedMeshAndHistory() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        auto* history = pm.undoStack();
        using Observation = std::pair<int, vtkIdType>;
        std::vector<Observation> historyNotifications;
        std::vector<Observation> gridNotifications;
        const auto observe = [&] {
            return Observation{history->index(), pm.gridData().grid()->GetNumberOfCells()};
        };
        QObject receiver;
        QObject::connect(history, &QUndoStack::indexChanged, &receiver, [&] {
            historyNotifications.push_back(observe());
        });
        QObject::connect(&pm, &Module::ProjectManager::gridChanged, &receiver, [&] {
            gridNotifications.push_back(observe());
        });

        QVERIFY(GridAxisEdit::apply(pm, 'X', {2.0, 1.0}, {2, 1}));
        QVERIFY(history->undo());
        QVERIFY(history->redo());
        const std::vector<Observation> expected{{1, 3}, {0, 2}, {1, 3}};
        QCOMPARE(historyNotifications, expected);
        QCOMPARE(gridNotifications, expected);
    }

    void spacingOnlyUndoRedo_signalsGridButNotAssignments() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QSignalSpy grid(&pm, &Module::ProjectManager::gridChanged);
        QSignalSpy assignments(&pm, &Module::ProjectManager::materialAssignmentsChanged);

        QVERIFY(GridAxisEdit::apply(pm, 'X', {2.0, 1.0}, {1, 1}));
        pm.undoStack()->undo();
        pm.undoStack()->redo();
        QCOMPARE(grid.count(), 3);
        QCOMPARE(assignments.count(), 0); // would reset the custom colour scale

        QVERIFY(GridAxisEdit::apply(pm, 'X', {2.0, 1.0}, {2, 1})); // refinement changes cells: the view needs both
        QCOMPARE(assignments.count(), 1);
        pm.undoStack()->undo();
        QCOMPARE(assignments.count(), 2);
    }

    void spacingOnlyEdit_applyUndoRedoEmitIdenticalSignals() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QSignalSpy grid(&pm, &Module::ProjectManager::gridChanged);
        QSignalSpy materials(&pm, &Module::ProjectManager::materialAssignmentsChanged);
        QSignalSpy bcs(&pm, &Module::ProjectManager::bcAssignmentsChanged);
        const auto counts = [&] { return std::array<int, 3>{int(grid.count()), int(materials.count()), int(bcs.count())}; };
        const auto reset = [&] { grid.clear(); materials.clear(); bcs.clear(); };

        QVERIFY(GridAxisEdit::apply(pm, 'X', {2.0, 1.0}, {1, 1}));
        const auto applied = counts();
        QCOMPARE(applied, (std::array<int, 3>{1, 0, 1})); // markers move with the nodes; colour scale survives
        reset();
        pm.undoStack()->undo();
        QCOMPARE(counts(), applied);
        reset();
        pm.undoStack()->redo();
        QCOMPARE(counts(), applied);
        reset();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 1.0}));
        QCOMPARE(counts(), applied);
    }

    void refineGrid_initialConditionOverridesFollowTheirNodes_undoRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1)); // nodes along X: 0 1 2, two rows (j) of three
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        pm.stressData().getStress(stressId)->nodeBCAssignments = {{2, bc}};
        auto& ic = pm.initialConditionData();
        ic.setNodeHead(2, 55.0); // the node at X = 2
        ic.setNodeHead(1, 44.0); // the node at X = 1: absent after the refine only if it moves wrongly

        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2)); // first layer splits: nodes at X = 0, 0.5, 1, 2
        QCOMPARE(ic.nodesWithOverrides().size(), size_t(2));
        QVERIFY(ic.hasNodeOverride(3)); // X = 2 is now node 3; node 2 = X 1
        QCOMPARE(ic.getNodeHead(3), 55.0);
        QCOMPARE(ic.getNodeHead(2), 44.0);
        QVERIFY(!ic.hasNodeOverride(1));
        QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, (std::map<long, int>{{3, bc}}));

        pm.undoStack()->undo(); // back on the unrefined numbering: same physical nodes, same ids as before
        QCOMPARE(ic.nodesWithOverrides().size(), size_t(2));
        QCOMPARE(ic.getNodeHead(2), 55.0);
        QCOMPARE(ic.getNodeHead(1), 44.0);
        QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, (std::map<long, int>{{2, bc}}));

        pm.undoStack()->redo();
        QCOMPARE(ic.getNodeHead(3), 55.0);
        QCOMPARE(ic.getNodeHead(2), 44.0);
        QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, (std::map<long, int>{{3, bc}}));
    }

    void removedNode_bcAndInitialConditionSurviveUndoRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int otherBc = pm.bcData().addBC(Model::BoundaryCondition("other", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        const int otherStress = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        auto& ic = pm.initialConditionData();
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2)); // nodes along X: 0 0.5 1 2 (ids 0..3)
        // The midpoint (node 1) exists only with 2 subdivisions; 3 subdivisions remove it.
        pm.stressData().getStress(stressId)->nodeBCAssignments = {{1, bc}, {3, bc}};
        pm.stressData().getStress(otherStress)->nodeBCAssignments = {{1, otherBc}};
        ic.setNodeHead(1, 77.0);
        ic.setNodeConcentration(1, 7.0);
        ic.setNodeHead(3, 55.0);
        ic.setNodeConcentration(3, 5.0);
        pm.markClean();

        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 3)); // nodes: 0 1/3 2/3 1 2
        QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, (std::map<long, int>{{4, bc}}));
        QVERIFY(!ic.hasNodeOverride(1));
        QCOMPARE(ic.getNodeHead(4), 55.0);
        QCOMPARE(*ic.getNodeState(4).concentration(), 5.0);

        const auto restored = [&] {
            QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, (std::map<long, int>{{1, bc}, {3, bc}}));
            QCOMPARE(pm.stressData().getStress(otherStress)->nodeBCAssignments, (std::map<long, int>{{1, otherBc}}));
            QCOMPARE(ic.nodesWithOverrides().size(), size_t(2));
            QCOMPARE(ic.getNodeHead(1), 77.0);
            QCOMPARE(ic.getNodeHead(3), 55.0);
            QCOMPARE(*ic.getNodeState(1).concentration(), 7.0);
            QCOMPARE(*ic.getNodeState(3).concentration(), 5.0);
        };
        for (int round = 0; round < 2; ++round) {
            pm.undoStack()->undo();
            restored();
            QVERIFY(!pm.isDirty()); // back at the clean point with the data it had
            pm.undoStack()->redo();
            QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, (std::map<long, int>{{4, bc}}));
            QVERIFY(!ic.hasNodeOverride(1));
            QCOMPARE(ic.getNodeHead(4), 55.0);
        }
        ic.setNodeHead(4, 91.0);
        pm.stressData().getStress(otherStress)->nodeBCAssignments[4] = otherBc;
        pm.undoStack()->undo();
        QCOMPARE(ic.getNodeHead(3), 91.0);
        QCOMPARE(pm.stressData().getStress(otherStress)->nodeBCAssignments,
                 (std::map<long, int>{{1, otherBc}, {3, otherBc}}));
        ic.setNodeHead(3, 92.0);
        pm.undoStack()->redo();
        QCOMPARE(ic.getNodeHead(4), 92.0);
        QCOMPARE(pm.stressData().getStress(otherStress)->nodeBCAssignments, (std::map<long, int>{{4, otherBc}}));
    }

    void applyUniformAfterRefineUndoRestoresEarlierGridOverrides() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        auto& ic = pm.initialConditionData();
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2)); // node 1 is the midpoint
        ic.setNodeHead(1, 77.0);
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 3)); // three splits drop the midpoint
        QVERIFY(ic.setUniformHead(100.0));
        QVERIFY(pm.applyUniformToAllNodes(0.0, 0.0));
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(!ic.hasNodeOverride(1) || ic.getNodeHead(1) != 77.0);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(ic.getNodeHead(1), 77.0);
        QVERIFY(pm.undoStack()->redo());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(ic.getNodeHead(0), 100.0);
    }

    void unchangedUniformApplyKeepsRefinementRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        auto& ic = pm.initialConditionData();
        QVERIFY(ic.setUniformHead(100.0));
        QVERIFY(pm.applyUniformToAllNodes(0.0, 0.0));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2)); // node 1 is the midpoint
        ic.setNodeHead(1, 66.0);
        pm.markClean(); // saved with the custom head
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.applyUniformToAllNodes(0.0, 0.0));
        QVERIFY(pm.undoStack()->redo());
        QVERIFY(!pm.isDirty());
        QCOMPARE(ic.getNodeHead(1), 66.0);
    }

    // An override set on a node that one side of a refinement lacks must come back whichever way history is walked.
    void refineThenOverrideMidpoint_undoRedoKeepsTheOverride() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        auto& ic = pm.initialConditionData();
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2)); // nodes along X: 0 0.5 1; node 1 is the midpoint
        ic.setNodeHead(1, 66.0);
        pm.markClean(); // saved with the override
        for (int round = 0; round < 3; ++round) {
            pm.undoStack()->undo();
            QVERIFY(!ic.hasNodeOverride(1)); // unrefined numbering: node 1 is X = 1, never overridden
            QVERIFY(pm.isDirty());
            pm.undoStack()->redo();
            QVERIFY(ic.hasNodeOverride(1));
            QCOMPARE(ic.getNodeHead(1), 66.0);
            QCOMPARE(ic.overrideCount(), size_t(1));
            QVERIFY(!pm.isDirty()); // back at the saved state, which really holds the override
        }
    }

    void overrideOnANodeTheRedoRemoves_comesBackOnTheNextUndo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        auto& ic = pm.initialConditionData();
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 3)); // 0.5 disappears; nodes 0 1/3 2/3 1
        pm.undoStack()->undo();                    // two subdivisions again: node 1 is the midpoint
        ic.setNodeHead(1, 42.0);
        for (int round = 0; round < 2; ++round) {
            pm.undoStack()->redo();
            QCOMPARE(ic.overrideCount(), size_t(0)); // the midpoint does not exist with three subdivisions
            pm.undoStack()->undo();
            QCOMPARE(ic.overrideCount(), size_t(1));
            QCOMPARE(ic.getNodeHead(1), 42.0);
        }
    }

    void refineThenAssignBCOnMidpoint_undoRedoKeepsTheAssignment() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        const auto& assigned = [&]() -> const std::map<long, int>& { return pm.stressData().getStress(stressId)->nodeBCAssignments; };
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        pm.stressData().getStress(stressId)->nodeBCAssignments = {{1, bc}}; // set outside the history, like a load
        pm.markClean();
        for (int round = 0; round < 3; ++round) {
            pm.undoStack()->undo();
            QVERIFY(assigned().empty());
            pm.undoStack()->redo();
            QCOMPARE(assigned(), (std::map<long, int>{{1, bc}}));
            QVERIFY(!pm.isDirty());
        }
    }

    // Spacing moves nodes but never renumbers them: node data is neither snapshotted nor remapped.
    void spacingOnlyEdit_leavesNodeDataUntouchedAndUnsnapshotted() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        auto& ic = pm.initialConditionData();
        constexpr long count = 1500000; // ids far past the 12 nodes: a remap would drop them
        auto data = ic.serialize();
        Model::State state;
        state.setHead(9.0);
        for (long id = 0; id < count; ++id) data.nodeOverrides[id] = state;
        ic.deserialize(data);
        QCOMPARE(ic.overrideCount(), size_t(count));
        QVERIFY(Module::GridState::capture(pm, false).nodes.overrides.empty());

        QElapsedTimer timer;
        timer.start();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0}));
        pm.undoStack()->undo();
        pm.undoStack()->redo();
        QVERIFY2(timer.elapsed() < 1000, qPrintable(QString("spacing edit/undo/redo took %1 ms").arg(timer.elapsed())));
        QCOMPARE(ic.overrideCount(), size_t(count));
        QCOMPARE(ic.getNodeHead(count - 1), 9.0);
    }

    // #283: material add and update are undoable, so these expectations changed.
    void materialEditsTrackDirtyStateAcrossSaveAndNoOps() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("materials.vsp");
        QVERIFY(Module::saveProjectFile(path, {}).ok());

        QCOMPARE(pm.addMaterial(Model::MaterialDefinition(0, "")), -1);
        QVERIFY(!pm.isDirty());
        Model::MaterialDefinition material(0, "sand");
        const int id = pm.addMaterial(material);
        QVERIFY(id > 0);
        QVERIFY(pm.isDirty());
        QVERIFY(pm.assignMaterialToCells({0}, id));
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0}));
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        QVERIFY(!pm.isDirty());

        const int historyCount = pm.undoStack()->count();
        QVERIFY(pm.updateMaterial(id, material));
        auto invalid = material;
        invalid.setPorosity(0.0);
        QVERIFY(!pm.updateMaterial(id, invalid));
        QVERIFY(!pm.isDirty());
        QCOMPARE(pm.undoStack()->count(), historyCount);
        QVERIFY(pm.undoStack()->canRedo());

        material.setKx(2.0e-5);
        QVERIFY(pm.updateMaterial(id, material));
        QCOMPARE(kx(pm, 0), 2.0e-5);
        QVERIFY(pm.isDirty());
        QCOMPARE(pm.undoStack()->count(), historyCount);
        QVERIFY(!pm.undoStack()->canRedo()); // #283: a pushed material edit drops the redo branch

        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 3.0e-5);
        QVERIFY(Module::saveProjectFile(path, {}).ok());
        QVERIFY(pm.updateMaterial(id, material)); // unchanged Material: the explicit override stays, nothing to save
        QCOMPARE(kx(pm, 0), 3.0e-5);
        QVERIFY(!pm.isDirty());
    }

    void boundaryConditionEditOutcomesPreserveHistoryOnNoOpAndRejection() {
        using Result = Module::BCEditResult;
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int stressId = pm.stressData().getCurrentStressId();
        pm.stressData().setCurrentStress(-1);
        QCOMPARE(pm.assignBCToNodes(bc, {0}), Result::Rejected);
        QCOMPARE(pm.removeNodeAssignments({0}), Result::Rejected);
        pm.stressData().setCurrentStress(stressId);
        QCOMPARE(pm.assignBCToNodes(bc, {0}), Result::Changed);
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0}));
        pm.undoStack()->undo(); // back to the assignment; the spacing edit waits as a redo
        QVERIFY(pm.undoStack()->canRedo());
        const int count = pm.undoStack()->count();
        const bool dirty = pm.isDirty();

        QCOMPARE(pm.removeNodeAssignments({5}), Result::Unchanged);
        QVERIFY(pm.undoStack()->canRedo());
        QCOMPARE(pm.undoStack()->count(), count);
        QCOMPARE(pm.isDirty(), dirty);

        QCOMPARE(pm.assignBCToNodes(bc, {0}), Result::Unchanged);
        QCOMPARE(pm.assignBCToNodes(bc, {9999}), Result::Rejected);
        QVERIFY(pm.undoStack()->canRedo());
        QCOMPARE(pm.undoStack()->count(), count);
        QCOMPARE(pm.isDirty(), dirty);

        QCOMPARE(pm.removeNodeAssignments({0}), Result::Changed);
        QVERIFY(!pm.undoStack()->canRedo());
        QVERIFY(pm.stressData().getStress(stressId)->nodeBCAssignments.empty());
    }

    void initialConditionOverrideMovedPastBaseNodeCount_isWithinRefinedNodeCount() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1)); // 8 nodes
        QCOMPARE(pm.gridData().totalRefinedNodes(), 8);
        pm.initialConditionData().setNodeHead(7, 33.0);
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2)); // 3 x 2 x 2 = 12 nodes; node 7 moves to 11
        QCOMPARE(pm.gridData().totalRefinedNodes(), 12);
        QVERIFY(pm.initialConditionData().hasNodeOverride(11));
        QVERIFY(11 < pm.gridData().totalRefinedNodes());
    }

    void invalidOverride_isRejectedAtSetTime() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1)); // 12 nodes
        auto& ic = pm.initialConditionData();

        Model::State negativeConc;
        negativeConc.setConcentration(-1.0);
        ic.setNodeState(1, negativeConc);
        ic.setNodeHead(2, std::nan(""));
        ic.setNodeConcentration(3, -5.0);
        QCOMPARE(ic.overrideCount(), size_t(0));

        Model::State ok;
        ok.setHead(5.0);
        QVERIFY(!pm.setNodeInitialState(-1, ok));
        QVERIFY(!pm.setNodeInitialState(12, ok)); // past the last node
        QVERIFY(!pm.setNodeInitialState(1, negativeConc));
        QCOMPARE(ic.overrideCount(), size_t(0));
        QVERIFY(pm.setNodeInitialState(11, ok));
        QCOMPARE(ic.getNodeHead(11), 5.0);
    }

    void uniformSetters_refuseWhatTheWriterRefuses_noSignalForNoOps() {
        Model::InitialConditionData ic;
        QSignalSpy spy(&ic, &Model::InitialConditionData::initialConditionsChanged);
        const double head = ic.uniformHead();
        ic.setUniformConcentration(-1.0);
        ic.setUniformHead(std::nan(""));
        ic.setUniformHead(std::numeric_limits<double>::infinity());
        QCOMPARE(ic.uniformConcentration(), 0.0);
        QCOMPARE(ic.uniformHead(), head);
        ic.setUniformHead(head); // identical: no-op
        QCOMPARE(spy.count(), 0);
        ic.setUniformHead(150000.0); // valid, and inside the panel's spin range: shown unclamped
        QVERIFY(!ic.setUniformHead(Model::InitialConditionData::kUniformLimit * 2)); // beyond the shared bound
        QVERIFY(!ic.setUniformConcentration(Model::InitialConditionData::kUniformLimit * 2));
        QCOMPARE(ic.uniformHead(), 150000.0);
        ic.setUniformConcentration(3.0);
        QCOMPARE(ic.uniformHead(), 150000.0); // each setter touches only its own field
        QCOMPARE(spy.count(), 2);
    }

    void bulkSetters_areAtomicAndSignalOnlyOnChange() {
        Model::InitialConditionData ic;
        QSignalSpy spy(&ic, &Model::InitialConditionData::initialConditionsChanged);
        QVERIFY(!ic.setNodesHead({0, -1}, 42.0)); // one bad id refuses the whole batch
        QVERIFY(!ic.setNodesHead({-1}, 42.0));
        QVERIFY(!ic.setNodesConcentration({0, -1}, 1.0));
        QVERIFY(!ic.setNodesConcentration({0}, -1.0));
        Model::State s;
        s.setHead(1.0);
        QVERIFY(!ic.setNodesState({-3, 0}, s));
        QCOMPARE(ic.overrideCount(), size_t(0));
        QCOMPARE(spy.count(), 0);

        QVERIFY(ic.setNodesHead({0, 1}, 42.0));
        QCOMPARE(ic.overrideCount(), size_t(2));
        QCOMPARE(spy.count(), 1);
        QVERIFY(ic.setNodesHead({0, 1}, 42.0)); // nothing changes: valid, but silent
        QVERIFY(ic.setNodesHead({}, 42.0));
        QCOMPARE(spy.count(), 1);
    }

    void initialConditionEdits_ownDirtyTracking() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1)); // 12 nodes
        auto& ic = pm.initialConditionData();
        Model::State ok;
        ok.setHead(5.0);
        Model::State bad;
        bad.setConcentration(-1.0);

        pm.markClean();
        QVERIFY(pm.setNodeInitialState(3, ok));
        QVERIFY(pm.isDirty());

        pm.markClean();
        QVERIFY(!pm.setNodeInitialState(99, ok)); // refused
        QVERIFY(!pm.setNodeInitialState(3, bad));
        QVERIFY(pm.setNodeInitialState(3, ok)); // identical
        QVERIFY(!pm.isDirty());

        ic.setUniformConcentration(-1.0); // refused
        ic.setUniformHead(ic.uniformHead()); // identical
        ic.setNodesHead({-1}, 1.0);
        ic.removeNodeOverride(7); // nothing there
        QVERIFY(!pm.isDirty());

        ic.setUniformHead(9.0);
        QVERIFY(pm.isDirty());
        pm.markClean();
        ic.setNodesConcentration({1, 2}, 4.0);
        QVERIFY(pm.isDirty());
        pm.markClean();
        ic.removeNodeOverride(1);
        QVERIFY(pm.isDirty());
        pm.markClean();
        ic.clearAllOverrides();
        QVERIFY(pm.isDirty());
        pm.markClean();
        ic.clearAllOverrides(); // already empty
        QVERIFY(!pm.isDirty());
    }

    void gridReplacement_resetsGridDataAndKeepsProjectDefinitions_data() {
        QTest::addColumn<bool>("variable");
        QTest::newRow("uniform") << false;
        QTest::newRow("variable") << true;
    }

    void gridReplacement_resetsGridDataAndKeepsProjectDefinitions() {
        QFETCH(bool, variable);
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({1.0, 1.0, 1.0, 1.0}, {1.0}, {1.0}, -3.0, -2.0, -1.0));
        QVERIFY(GridAxisEdit::refine(pm, 'Y', 0, 0, 2));

        const int firstStress = pm.addStress(Model::Stress());
        const int secondStress = pm.addStress(Model::Stress());
        const int bc = pm.addBC(Model::BoundaryCondition("Fixed head", Model::BCType::Head));
        for (const int stress : {firstStress, secondStress}) {
            pm.stressData().setCurrentStress(stress);
            QCOMPARE(pm.assignBCToNodes(bc, {1}), Module::BCEditResult::Changed);
        }
        Model::WellDefinition well;
        well.setName("Observation");
        const int wellId = pm.addWell(well);
        Model::WellStressAssignment monitoring;
        monitoring.setMonitoring(true);
        pm.assignWellToStress(firstStress, wellId, monitoring);

        constexpr auto property = Model::HydroProperty::Kx;
        auto baseMaterial = *pm.materialData().getMaterial(1);
        baseMaterial.setProperty(property, 3.0);
        QVERIFY(pm.updateMaterial(1, baseMaterial));
        Model::MaterialDefinition sand(0, "Sand");
        sand.setHomogeneous(false);
        sand.setProperty(property, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                     1.0, 1.0, 1.0, property));
        const int sandId = pm.addMaterial(sand);
        QVERIFY(pm.assignMaterialToCells({0, 7}, sandId));

        QVERIFY(pm.setUniformInitialHead(37.5));
        QVERIFY(pm.setUniformInitialConcentration(0.25));
        Model::State node;
        node.setHead(44.0);
        node.setConcentration(0.75);
        QVERIFY(pm.setNodeInitialState(1, node));

        pm.markClean();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'Z', {2.0}));
        QVERIFY(GridAxisEdit::setSpacing(pm, 'Z', {3.0}));
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->canUndo());
        QVERIFY(pm.undoStack()->canRedo());
        QVERIFY(pm.materialData().setCachedRandomFields({{sandId, property, {1.0, 2.0, 3.0, 4.0}}}));
        CellEdit::setProperty(pm, 0, property, 17.0);
        QCOMPARE(kx(pm, 0), 17.0);

        const auto& grid = pm.gridData();
        const auto* oldMesh = grid.grid();
        const auto oldAssignments = pm.materialData().getAllCellAssignments();
        const int oldHistoryIndex = pm.undoStack()->index();
        if (variable) {
            QVERIFY(!pm.createVariableGrid({1e16, 1.0}, {1.0}, {1.0}));
        } else {
            QVERIFY(!pm.createNewGrid(2, 1, 1, 1e308, 1.0, 1.0));
        }
        QCOMPARE(grid.grid(), oldMesh);
        QVERIFY(pm.materialData().getAllCellAssignments() == oldAssignments);
        QCOMPARE(pm.undoStack()->index(), oldHistoryIndex);
        QVERIFY(pm.undoStack()->canRedo());
        QVERIFY(pm.isDirty());

        const auto checkAssignments = [&] {
            QVERIFY(grid.grid());
            QCOMPARE(grid.grid()->GetNumberOfCells(), 6);
            QCOMPARE(pm.materialData().getAllCellAssignments().size(), size_t(6));
            for (int cell = 0; cell < 6; ++cell) {
                QCOMPARE(materialIdOf(pm, cell), 1);
                QCOMPARE(kx(pm, cell), 3.0);
                QVERIFY(grid.cellPropertyMask(cell).none());
            }
            for (const int stress : {firstStress, secondStress}) {
                QVERIFY(pm.stressData().getStress(stress));
                QVERIFY(pm.stressData().getStress(stress)->nodeBCAssignments.empty());
            }
            QCOMPARE(pm.initialConditionData().overrideCount(), size_t(0));
        };
        QObject receiver;
        QObject::connect(&pm, &Module::ProjectManager::materialAssignmentsChanged, &receiver, checkAssignments);
        QObject::connect(&pm, &Module::ProjectManager::bcAssignmentsChanged, &receiver, checkAssignments);
        QObject::connect(pm.undoStack(), &QUndoStack::indexChanged, &receiver, [&] {
            checkAssignments();
            QVERIFY(pm.isDirty());
        });
        QSignalSpy replaced(&pm, &Module::ProjectManager::projectReplaced);

        if (variable) {
            QVERIFY(pm.createVariableGrid({2.0, 3.0, 4.0}, {5.0, 6.0}, {7.0}, 10.0, 20.0, 30.0));
            QCOMPARE(grid.xSpacing(), (std::vector<double>{2.0, 3.0, 4.0}));
            QCOMPARE(grid.ySpacing(), (std::vector<double>{5.0, 6.0}));
        } else {
            QVERIFY(pm.createNewGrid(3, 2, 1, 2.0, 5.0, 7.0));
            QCOMPARE(grid.xSpacing(), (std::vector<double>{2.0, 2.0, 2.0}));
            QCOMPARE(grid.ySpacing(), (std::vector<double>{5.0, 5.0}));
        }
        QCOMPARE(grid.zSpacing(), std::vector<double>{7.0});
        QCOMPARE(grid.nx(), 3);
        QCOMPARE(grid.ny(), 2);
        QCOMPARE(grid.nz(), 1);
        QCOMPARE(grid.refinedNx(), 3);
        QCOMPARE(grid.refinedNy(), 2);
        QCOMPARE(grid.refinedNz(), 1);
        const std::array<double, 6> expectedBounds =
            variable ? std::array{10.0, 19.0, 20.0, 31.0, 30.0, 37.0} : std::array{0.0, 6.0, 0.0, 10.0, 0.0, 7.0};
        QVERIFY(grid.grid());
        const auto* bounds = grid.grid()->GetBounds();
        for (size_t i = 0; i < expectedBounds.size(); ++i) {
            QCOMPARE(bounds[i], expectedBounds[i]);
        }
        QCOMPARE(grid.originX(), expectedBounds[0]);
        QCOMPARE(grid.originY(), expectedBounds[2]);
        QCOMPARE(grid.originZ(), expectedBounds[4]);
        QCOMPARE(replaced.count(), 1);
        checkAssignments();
        QVERIFY(pm.materialData().cachedRandomFields().empty());
        QVERIFY(!pm.undoStack()->canUndo());
        QVERIFY(!pm.undoStack()->canRedo());
        QVERIFY(pm.isDirty());

        const auto* keptSand = pm.materialData().getMaterial(sandId);
        QVERIFY(keptSand);
        QCOMPARE(keptSand->name(), std::string("Sand"));
        const auto* keptBC = pm.bcData().getBC(bc);
        QVERIFY(keptBC);
        QCOMPARE(keptBC->getName(), std::string("Fixed head"));
        const auto* keptWell = pm.wellData().getWell(wellId);
        QVERIFY(keptWell);
        QCOMPARE(keptWell->name(), well.name());
        const auto* keptAssignment = pm.getWellAssignment(firstStress, wellId);
        QVERIFY(keptAssignment);
        QVERIFY(keptAssignment->isMonitoring());
        QCOMPARE(pm.initialConditionData().uniformHead(), 37.5);
        QCOMPARE(pm.initialConditionData().uniformConcentration(), 0.25);
    }

    void gridReplacement_leavesCellsUnassignedWhenDefaultMaterialIsMissing() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        constexpr int defaultId = Model::MaterialData::kDefaultMaterialId;
        const int alternative = pm.addMaterial(Model::MaterialDefinition(0, "Sand"));
        QVERIFY(pm.removeMaterial(defaultId));
        const auto checkAssignments = [&] {
            QVERIFY(!pm.materialData().getMaterial(defaultId));
            QVERIFY(pm.materialData().getMaterial(alternative));
            QVERIFY(pm.materialData().getAllCellAssignments().empty());
        };
        QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
        checkAssignments();
        QVERIFY(pm.assignMaterialToCells({0, 1}, alternative));
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 17.0);
        QVERIFY(pm.createVariableGrid({1.0, 2.0}, {1.0}, {1.0}));
        checkAssignments();
        QVERIFY(pm.gridData().cellPropertyMask(0).none());
        QVERIFY(kx(pm, 0) != 17.0);
    }

    void mixedMaterialAssignmentClearsMatchingExplicitOverrides() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 1, 1));
        const int material = pm.materialData().getCellMaterialId(0);
        const int other = pm.addMaterial(Model::MaterialDefinition(0, "Sand"));
        QVERIFY(other != material);
        QVERIFY(pm.assignMaterialToCells({1}, other));
        constexpr auto property = Model::HydroProperty::Kx;
        const double matching = kx(pm, 0);
        const double previous = kx(pm, 1);
        CellEdit::setProperty(pm, 0, property, matching);
        CellEdit::setProperty(pm, 2, property, 42.0);
        const auto matchingMask = pm.gridData().cellPropertyMask(0);
        QVERIFY(matchingMask.test(static_cast<size_t>(property)));
        pm.markClean();

        int changed = -1;
        // An override equal to its Material value is still an override: re-assigning clears it.
        QVERIFY(pm.assignMaterialToCells({0}, material, &changed));
        QCOMPARE(changed, 1);
        QVERIFY(pm.gridData().cellPropertyMask(0).none());
        QCOMPARE(kx(pm, 0), matching);
        QVERIFY(pm.isDirty());
        QVERIFY(!pm.assignMaterialToCells({1, 3}, material, &changed));
        QCOMPARE(changed, 0);
        QCOMPARE(pm.materialData().getCellMaterialId(1), other);

        QVERIFY(pm.assignMaterialToCells({0, 1, 2}, material, &changed));
        QVERIFY(pm.gridData().cellPropertyMask(0).none());
        QCOMPARE(changed, 2);
        QCOMPARE(pm.materialData().getCellMaterialId(1), material);
        QCOMPARE(kx(pm, 2), matching);
        QVERIFY(pm.gridData().cellPropertyMask(2).none());
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(pm.materialData().getCellMaterialId(1), other);
        QCOMPARE(kx(pm, 1), previous);
        QCOMPARE(kx(pm, 2), 42.0);
        QVERIFY(pm.gridData().cellPropertyMask(2).test(static_cast<size_t>(property)));
        QVERIFY(pm.isDirty()); // the first assignment is still on the stack
        QVERIFY(pm.assignMaterialToCells({0, 0}, material, &changed));
        QCOMPARE(changed, 0);
        QVERIFY(pm.undoStack()->canRedo());

        CellEdit::setProperty(pm, 1, property, 17.0);
        const auto interveningMask = pm.gridData().cellPropertyMask(1);
        QVERIFY(interveningMask.test(static_cast<size_t>(property)));
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(kx(pm, 1), matching);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(kx(pm, 1), 17.0);
        QVERIFY(pm.gridData().cellPropertyMask(1) == interveningMask);
        QCOMPARE(kx(pm, 0), matching);
        QVERIFY(pm.gridData().cellPropertyMask(0).none());

        QVERIFY(pm.assignMaterialToCells({1, 1}, material, &changed));
        QCOMPARE(changed, 1);
    }

    void gridReplacement_failureKeepsGridAndHistory() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 2.0}));
        pm.markClean();
        const auto* mesh = pm.gridData().grid();
        const auto assignments = pm.materialData().getAllCellAssignments();
        QSignalSpy historyChanged(pm.undoStack(), &QUndoStack::indexChanged);
        QSignalSpy dirtyChanged(&pm, &Module::ProjectManager::dirtyChanged);

        QScopedValueRollback probe(pm.gridEditCommitProbe_, +[] { throw std::bad_alloc(); });
        QVERIFY(!pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
        QVERIFY(!pm.createVariableGrid({3.0}, {1.0}, {1.0}));
        QCOMPARE(pm.gridData().grid(), mesh);
        QVERIFY(pm.materialData().getAllCellAssignments() == assignments);
        QVERIFY(pm.undoStack()->canUndo());
        QVERIFY(!pm.isDirty());
        QCOMPARE(historyChanged.count(), 0);
        QCOMPARE(dirtyChanged.count(), 0);
    }

    // Characterisation of ProjectUndoStack::step: with nothing to undo or redo it reports success and emits nothing.
    void gridStep_emptyStackUndoRedoIsASilentNoOp() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QCOMPARE(pm.undoStack()->count(), 0);
        QSignalSpy grid(&pm, &Module::ProjectManager::gridChanged);
        QSignalSpy dirty(&pm, &Module::ProjectManager::dirtyChanged);
        QSignalSpy index(pm.undoStack(), &QUndoStack::indexChanged);
        const bool wasDirty = pm.isDirty();
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(grid.count() + dirty.count() + index.count(), 0);
        QCOMPARE(pm.isDirty(), wasDirty);

        // The same holds at both ends of a non-empty history.
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0}));
        QVERIFY(!pm.undoStack()->canRedo());
        grid.clear();
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(grid.count(), 0);
        QCOMPARE(pm.gridData().xSpacing(), (std::vector<double>{2.0, 1.0}));
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(!pm.undoStack()->canUndo());
        grid.clear();
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(grid.count(), 0);
        QCOMPARE(pm.gridData().xSpacing(), (std::vector<double>{1.0, 1.0}));
    }

    // Characterisation: a grid step publishes the dirty state once, and landing on the saved state is clean.
    void gridStep_publishesDirtyOnceAndLandsClean() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        pm.markClean();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {3.0, 1.0}));
        QVERIFY(pm.isDirty());
        QSignalSpy dirty(&pm, &Module::ProjectManager::dirtyChanged);
        QSignalSpy index(pm.undoStack(), &QUndoStack::indexChanged);

        QVERIFY(pm.undoStack()->undo());
        QVERIFY(!pm.isDirty());
        QCOMPARE(dirty.count(), 1);
        QCOMPARE(dirty.last().at(0).toBool(), false);
        QCOMPARE(index.count(), 1);

        QVERIFY(pm.undoStack()->redo());
        QVERIFY(pm.isDirty());
        QCOMPARE(dirty.count(), 2);
        QCOMPARE(dirty.last().at(0).toBool(), true);
        QCOMPARE(index.count(), 2);
    }

    void gridHistory_restoresMaterialRunsAndTransfersLaterEdits() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 1, 1));
        Model::MaterialDefinition material(0, "sand");
        material.setProperty(Model::HydroProperty::Kx, 1.0);
        const int sand = pm.addMaterial(material);
        QVERIFY(pm.assignMaterialToCells({0, 1, 2}, sand));
        const long outside = std::numeric_limits<long>::max();
        pm.materialData().assignMaterialToCell(outside, sand);

        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        for (long cell = 0; cell < 4; ++cell) QCOMPARE(materialIdOf(pm, cell), sand);
        QCOMPARE(materialIdOf(pm, outside), 0);
        QVERIFY(pm.undoStack()->undo());
        for (long cell = 0; cell < 3; ++cell) QCOMPARE(materialIdOf(pm, cell), sand);
        QCOMPARE(materialIdOf(pm, outside), sand);

        CellEdit::setProperty(pm, 2, Model::HydroProperty::Kx, 4.0);
        QVERIFY(pm.undoStack()->redo());
        for (long cell = 0; cell < 4; ++cell) QCOMPARE(materialIdOf(pm, cell), sand);
        QCOMPARE(materialIdOf(pm, outside), 0);
        QCOMPARE(kx(pm, 3), 4.0);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(materialIdOf(pm, outside), sand);
        QCOMPARE(materialIdOf(pm, 2), sand);
        QCOMPARE(kx(pm, 2), 4.0);
    }

    void gridHistory_newMaterialAssignmentAfterUndoDiscardsRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        const int original = materialIdOf(pm, 0);
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->canRedo());

        QVERIFY(pm.assignMaterialToCells({0}, sand));
        QCOMPARE(materialIdOf(pm, 0), sand);
        QVERIFY(!pm.undoStack()->canRedo());
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(materialIdOf(pm, 0), original);
    }

    void refineGrid_remapsMaterialsAndNodes_undoRedo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 2)); // layer 0 = cells 0..3, layer 1 = 4..7

        Model::MaterialDefinition mat(0, "sand");
        mat.setProperty(Model::HydroProperty::Kx, 7.5e-4);
        mat.setProperty(Model::HydroProperty::Ky, 7.5e-4);
        mat.setProperty(Model::HydroProperty::Kz, 7.5e-4);
        const int sand = pm.addMaterial(mat);
        const int base = materialIdOf(pm, 0);
        QVERIFY(sand > 0 && base > 0 && sand != base);
        QVERIFY(pm.assignMaterialToCells({1, 7}, sand));
        QVERIFY(pm.assignMaterialToCells({2}, 0)); // "Not Used" must stay not used

        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        auto* stress = pm.stressData().getStress(stressId);
        stress->nodeBCAssignments = {{9, 5}, {18, 6}}; // base nodes (0,0,1) and (0,0,2), 3x3 nodes per layer
        const int stackBefore = pm.undoStack()->count();

        QVERIFY(!GridAxisEdit::refine(pm, 'Z', 0, 0, 1));  // level out of range
        QVERIFY(!GridAxisEdit::refine(pm, 'Z', 0, 2, 2));  // layer out of range
        QCOMPARE(pm.undoStack()->count(), stackBefore);

        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 2)); // layer 0 splits in two: 3 layers of 4 cells
        QCOMPARE(pm.undoStack()->count(), stackBefore + 1);
        const auto afterRefine = [&] {
            QCOMPARE(pm.gridData().nz(), 2); // base layer range is unchanged
            QCOMPARE(int(pm.gridData().zRefinement()[0]), 2);
            QCOMPARE(int(pm.gridData().zRefinement()[1]), 0);
            QCOMPARE(int(pm.gridData().grid()->GetNumberOfCells()), 12);
            QCOMPARE(materialIdOf(pm, 1), sand);  // old cell 1 -> new cells 1 and 5
            QCOMPARE(materialIdOf(pm, 5), sand);
            QCOMPARE(materialIdOf(pm, 11), sand); // old cell 7 (layer 1) -> new layer 2
            QCOMPARE(materialIdOf(pm, 7), base);
            QCOMPARE(materialIdOf(pm, 2), 0);     // old cell 2 -> new cells 2 and 6
            QCOMPARE(materialIdOf(pm, 6), 0);
            QCOMPARE(materialIdOf(pm, 0), base);
            // old nodes keep their BC; they sit on new z-node rows 2 and 3
            const auto expected = std::map<long, int>{{18, 5}, {27, 6}};
            QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, expected);
        };
        afterRefine();

        pm.undoStack()->undo();
        QCOMPARE(int(pm.gridData().zRefinement()[0]), 0);
        QCOMPARE(int(pm.gridData().grid()->GetNumberOfCells()), 8);
        QCOMPARE(materialIdOf(pm, 1), sand);
        QCOMPARE(materialIdOf(pm, 7), sand);
        QCOMPARE(materialIdOf(pm, 2), 0);
        QCOMPARE(materialIdOf(pm, 5), base);
        QCOMPARE(kx(pm, 1), 7.5e-4);
        const auto original = std::map<long, int>{{9, 5}, {18, 6}};
        QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, original);

        pm.undoStack()->redo();
        afterRefine();
    }

    void removeMaterial_blocksInUse() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "clay"));
        QVERIFY(pm.assignMaterialToCells({0, 1}, id));
        QCOMPARE(pm.materialCellCount(id), 2);

        const int stack = pm.undoStack()->count();
        QVERIFY(!pm.removeMaterial(id));
        QVERIFY(pm.materialData().getMaterial(id) != nullptr);
        QCOMPARE(pm.undoStack()->count(), stack); // rejected: nothing pushed
    }

    void removeMaterial_unusedIsUndoable() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int a = pm.addMaterial(Model::MaterialDefinition(0, "a"));
        const int b = pm.addMaterial(Model::MaterialDefinition(0, "b"));
        QCOMPARE(pm.materialCellCount(a), 0);

        QVERIFY(pm.removeMaterial(a));
        QVERIFY(pm.materialData().getMaterial(a) == nullptr);
        QVERIFY(pm.materialData().getMaterial(b) != nullptr);

        pm.undoStack()->undo();
        const auto* back = pm.materialData().getMaterial(a);
        QVERIFY(back != nullptr);
        QCOMPARE(back->name(), std::string("a")); // same id and content
        const auto& all = pm.materialData().getAllMaterials();
        QCOMPARE(all.size(), size_t(4)); // Not_Used, Material1, a, b: original order
        QCOMPARE(all[2].id(), a);
        QCOMPARE(all[3].id(), b);

        pm.undoStack()->redo();
        QVERIFY(pm.materialData().getMaterial(a) == nullptr);
    }

    void addMaterial_isUndoable() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int before = pm.undoStack()->count();
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(sand > 0);
        QCOMPARE(pm.undoStack()->count(), before + 1);

        pm.undoStack()->undo();
        QVERIFY(pm.materialData().getMaterial(sand) == nullptr);

        pm.undoStack()->redo();
        QVERIFY(pm.materialData().getMaterial(sand) != nullptr);
    }

    void updateMaterial_isUndoable() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        pm.undoStack()->clear();

        auto edited = *pm.materialData().getMaterial(sand);
        edited.setName("gravel");
        QVERIFY(pm.updateMaterial(sand, edited));
        QCOMPARE(pm.undoStack()->count(), 1);

        pm.undoStack()->undo();
        QCOMPARE(pm.materialData().getMaterial(sand)->name(), std::string("sand"));

        pm.undoStack()->redo();
        QCOMPARE(pm.materialData().getMaterial(sand)->name(), std::string("gravel"));
    }

    // #283 review: a material command whose write fails leaves the stack, so it never claims a state it did not reach.
    // The material is removed behind the stack's back: no ProjectManager path makes these writes fail.
    void materialCommand_failedWriteDropsTheCommand() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        auto* stack = pm.undoStack();

        // Update undo fails
        int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        stack->clear();
        auto edited = *pm.materialData().getMaterial(sand);
        edited.setName("gravel");
        QVERIFY(pm.updateMaterial(sand, edited));
        QVERIFY(pm.materialData().removeMaterial(sand));
        stack->undo();
        QCOMPARE(stack->count(), 0);
        QVERIFY(!stack->canRedo());

        // Update redo fails
        sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        stack->clear();
        edited = *pm.materialData().getMaterial(sand);
        edited.setName("gravel");
        QVERIFY(pm.updateMaterial(sand, edited));
        stack->undo();
        QVERIFY(pm.materialData().removeMaterial(sand));
        stack->redo();
        QCOMPARE(stack->count(), 0);
        QVERIFY(!stack->canUndo());

        // Add undo fails
        stack->clear();
        sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.materialData().removeMaterial(sand));
        stack->undo();
        QCOMPARE(stack->count(), 0);
        QVERIFY(!stack->canRedo());
        QVERIFY(pm.materialData().getMaterial(sand) == nullptr);
    }

    // #283 review: a dropped undo leaves the data unreverted, so the project stays Dirty even though Qt moves the
    // index back onto the saved point.
    void materialCommand_failedUndoKeepsProjectDirty() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        pm.markClean();
        auto edited = *pm.materialData().getMaterial(sand);
        edited.setName("gravel");
        QVERIFY(pm.updateMaterial(sand, edited));
        QVERIFY(pm.materialData().removeMaterial(sand)); // behind the stack's back, so the undo cannot apply
        pm.undoStack()->undo();
        QCOMPARE(pm.undoStack()->count(), 1); // only the add is left
        QVERIFY(pm.isDirty());
    }

    // #283 review: a random material added, undone and redone comes back with the cache it had after the add.
    void addMaterial_undoRedoKeepsRandomFieldCache() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        constexpr auto kxProperty = Model::HydroProperty::Kx;
        Model::MaterialDefinition sand(0, "Sand");
        sand.setHomogeneous(false);
        sand.setProperty(kxProperty, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                        1.0, 1.0, 1.0, kxProperty));
        const int sandId = pm.addMaterial(sand);
        const auto afterAdd = pm.materialData().cachedRandomFields();
        pm.undoStack()->undo();
        QVERIFY(pm.materialData().getMaterial(sandId) == nullptr);
        QVERIFY(std::ranges::none_of(pm.materialData().cachedRandomFields(),
                                     [&](const auto& field) { return field.materialId == sandId; }));
        pm.undoStack()->redo();
        const auto afterRedo = pm.materialData().cachedRandomFields();
        QCOMPARE(afterRedo.size(), afterAdd.size());
        for (size_t i = 0; i < afterAdd.size(); ++i) {
            QCOMPARE(afterRedo[i].materialId, afterAdd[i].materialId);
            QCOMPARE(afterRedo[i].values, afterAdd[i].values);
        }
    }

    // #283: material edits track dirty state and notify the GUI on undo and redo.
    void materialEdits_undoRedoTrackDirtyAndSignals() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        pm.markClean();
        QSignalSpy changed(&pm.materialData(), &Model::MaterialData::materialsChanged);

        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.isDirty());
        pm.undoStack()->undo();
        QVERIFY(!pm.isDirty());
        const int afterUndo = changed.count();
        pm.undoStack()->redo();
        QVERIFY(pm.isDirty());
        QVERIFY(changed.count() > afterUndo);

        pm.markClean();
        auto edited = *pm.materialData().getMaterial(sand);
        edited.setName("gravel");
        QVERIFY(pm.updateMaterial(sand, edited));
        QVERIFY(pm.isDirty());
        const int beforeUndo = changed.count();
        pm.undoStack()->undo();
        QVERIFY(!pm.isDirty());
        QVERIFY(changed.count() > beforeUndo);
    }

    // #283: undoing an update restores the cells that inherit from the material and keeps explicit overrides.
    void updateMaterial_undoRedoOnAssignedCellsKeepsOverrides() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        Model::MaterialDefinition sand(0, "sand");
        sand.setProperty(Model::HydroProperty::Kx, 1.0e-3);
        const int id = pm.addMaterial(sand);
        QVERIFY(pm.assignMaterialToCells({0, 1}, id));
        CellEdit::setProperty(pm, 1, Model::HydroProperty::Kx, 5.0e-3);

        auto edited = *pm.materialData().getMaterial(id);
        edited.setProperty(Model::HydroProperty::Kx, 2.0e-3);
        QVERIFY(pm.updateMaterial(id, edited));
        QCOMPARE(kx(pm, 0), 2.0e-3);
        QCOMPARE(kx(pm, 1), 5.0e-3);

        pm.undoStack()->undo();
        QCOMPARE(kx(pm, 0), 1.0e-3);
        QCOMPARE(kx(pm, 1), 5.0e-3);
        pm.undoStack()->redo();
        QCOMPARE(kx(pm, 0), 2.0e-3);
        QCOMPARE(kx(pm, 1), 5.0e-3);
    }

    // #283 review: undoing an edit of a random material restores its field. The imported field is not regenerable
    // from its seed, so an undo that regenerates instead of restoring loses it.
    void updateMaterial_undoRedoRestoresRandomField() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        constexpr auto kxProperty = Model::HydroProperty::Kx;
        Model::MaterialDefinition sand(0, "Sand");
        sand.setHomogeneous(false);
        sand.setProperty(kxProperty, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                        1.0, 1.0, 1.0, kxProperty));
        const int sandId = pm.addMaterial(sand);
        QVERIFY(pm.materialData().setCachedRandomFields({{sandId, kxProperty, {0.1, 0.2, 0.3, 0.4}}}));
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3}, sandId)); // after the field, so the cells inherit it
        const auto kxField = [&] {
            for (const auto& field : pm.materialData().cachedRandomFields()) {
                if (field.materialId == sandId && field.property == kxProperty) return field.values;
            }
            return std::vector<double>{};
        };
        const auto original = kxField();
        const auto originalCells = pm.gridData().cellProperties();

        auto edited = *pm.materialData().getMaterial(sandId);
        auto randomKx = edited.getProperty(kxProperty);
        randomKx.variance = 0.8;
        edited.setProperty(kxProperty, randomKx);
        QVERIFY(pm.updateMaterial(sandId, edited));
        const auto updated = kxField();
        const auto updatedCells = pm.gridData().cellProperties();
        QVERIFY(updated != original);

        pm.undoStack()->undo();
        QCOMPARE(kxField(), original);
        compareCellProperties(pm, originalCells);
        pm.undoStack()->redo();
        QCOMPARE(kxField(), updated);
        compareCellProperties(pm, updatedCells);
    }

    void removeBC_isOneUndoableOperationAcrossStresses() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();

        Model::BoundaryCondition head("h", Model::BCType::Head);
        head.getFlowBC() = Model::BCDefinition(5.0);
        Model::BoundaryCondition other("o", Model::BCType::Head);
        other.getFlowBC() = Model::BCDefinition(9.0);
        const int bc = pm.bcData().addBC(head);
        const int keep = pm.bcData().addBC(other);

        const int s1 = pm.stressData().addStress(Model::Stress());
        const int s2 = pm.stressData().addStress(Model::Stress());
        auto& a1 = pm.stressData().getStress(s1)->nodeBCAssignments;
        auto& a2 = pm.stressData().getStress(s2)->nodeBCAssignments;
        a1 = {{1, bc}, {2, bc}, {3, keep}};
        a2 = {{2, bc}, {4, bc}}; // node 2 is shared: 3 distinct nodes, not 4

        QCOMPARE(pm.bcAssignedNodeCount(bc), 3);

        const int stackBefore = pm.undoStack()->count();
        QVERIFY(pm.removeBC(bc));
        QCOMPARE(pm.undoStack()->count(), stackBefore + 1);
        QVERIFY(!pm.bcData().getBC(bc));
        QCOMPARE(pm.bcAssignedNodeCount(bc), 0);
        QCOMPARE(a1, (std::map<long, int>{{3, keep}}));
        QVERIFY(a2.empty());

        pm.undoStack()->undo();
        QVERIFY(pm.bcData().getBC(bc));
        QCOMPARE(pm.bcData().getBC(bc)->getName(), std::string("h"));
        QCOMPARE(a1, (std::map<long, int>{{1, bc}, {2, bc}, {3, keep}}));
        QCOMPARE(a2, (std::map<long, int>{{2, bc}, {4, bc}}));
        QCOMPARE(pm.bcAssignedNodeCount(bc), 3);

        pm.undoStack()->redo();
        QVERIFY(!pm.bcData().getBC(bc));
        QCOMPARE(a1, (std::map<long, int>{{3, keep}}));
        QVERIFY(a2.empty());
        QVERIFY(pm.bcData().getBC(keep));
    }

    // Pins the signal order the comments in RemoveBCCommand::undo/redo describe: a slot running on bcsChanged already
    // sees the assignments in their final state, and bcAssignmentsChanged follows it.
    void removeBC_undoRedoSignalOrder() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int s = pm.stressData().addStress(Model::Stress());
        const auto& nodes = pm.stressData().getStress(s)->nodeBCAssignments;
        pm.stressData().getStress(s)->nodeBCAssignments = {{1, bc}, {2, bc}};

        QStringList log;
        const QObject ctx;
        connect(&pm.bcData(), &Model::BoundaryConditionData::bcsChanged, &ctx, [&] {
            log << QString("bcsChanged bc=%1 nodes=%2").arg(pm.bcData().getBC(bc) ? 1 : 0).arg(nodes.size());
        });
        connect(&pm, &Module::ProjectManager::bcAssignmentsChanged, &ctx, [&] {
            log << QString("bcAssignmentsChanged nodes=%1").arg(nodes.size());
        });

        QVERIFY(pm.removeBC(bc));
        QCOMPARE(log, (QStringList{"bcsChanged bc=0 nodes=0", "bcAssignmentsChanged nodes=0"}));

        log.clear();
        pm.undoStack()->undo();
        QCOMPARE(log, (QStringList{"bcsChanged bc=1 nodes=2", "bcAssignmentsChanged nodes=2"}));

        log.clear();
        pm.undoStack()->redo();
        QCOMPARE(log, (QStringList{"bcsChanged bc=0 nodes=0", "bcAssignmentsChanged nodes=0"}));
    }

    // ---- dirty state comes from the undo stack ----

    void dirty_editMakesDirty_undoBackToSavedClears() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(!pm.isDirty());
        QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));
        pm.markClean(); // saved here
        QVERIFY(!pm.isDirty());

        const int id = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        pm.markClean();
        QVERIFY(pm.assignMaterialToCells({0}, id));
        QVERIFY(pm.isDirty());

        pm.undoStack()->undo();
        QVERIFY(!pm.isDirty());
        pm.undoStack()->redo();
        QVERIFY(pm.isDirty());
    }

    void dirty_markCleanAfterEdit_undoPastSavePointIsDirty() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.assignMaterialToCells({0}, id));
        pm.markClean();
        QVERIFY(!pm.isDirty());

        pm.undoStack()->undo(); // away from the saved state
        QVERIFY(pm.isDirty());
        pm.undoStack()->redo(); // back to it
        QVERIFY(!pm.isDirty());
    }

    // #283: material add and update are undoable, so these expectations changed.
    void dirty_markDirtyCoversNonUndoableChange() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        pm.markClean();
        const int historyCount = pm.undoStack()->count();

        pm.markDirty();
        QVERIFY(pm.isDirty());
        QCOMPARE(pm.undoStack()->count(), historyCount); // #283: markDirty() alone pushes nothing

        // An undo round trip cannot clear a non-undoable change.
        QVERIFY(pm.assignMaterialToCells({0}, id));
        pm.undoStack()->undo();
        QVERIFY(pm.isDirty());

        pm.markClean();
        QVERIFY(!pm.isDirty());
    }

    void dirty_settingsChangeMarksDirty() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(!pm.isDirty());
        // A real change marks the project dirty; writing back the stored settings does not (see writesOfStoredValuesLeaveProjectClean).
        auto changed = pm.modelSettings();
        changed.setMaxIterations(changed.maxIterations() + 1);
        QVERIFY(pm.updateModelSettings(changed));
        QVERIFY(pm.isDirty());
    }

    void dirty_newProjectResetsToClean() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.assignMaterialToCells({0}, id));
        QVERIFY(pm.isDirty());

        pm.newProject();
        QVERIFY(!pm.isDirty());
        QCOMPARE(pm.undoStack()->count(), 0);
        QVERIFY(!pm.undoStack()->canUndo());
    }

    void dirty_dirtyChangedEmitsOnlyOnTransition() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        pm.markClean();

        QSignalSpy spy(&pm, &Module::ProjectManager::dirtyChanged);
        QVERIFY(pm.assignMaterialToCells({0}, id));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.last().at(0).toBool(), true);

        QVERIFY(pm.assignMaterialToCells({1}, id)); // already dirty
        QCOMPARE(spy.count(), 1);

        pm.undoStack()->undo();
        QCOMPARE(spy.count(), 1);
        pm.undoStack()->undo(); // saved state again
        QCOMPARE(spy.count(), 2);
        QCOMPARE(spy.last().at(0).toBool(), false);

        pm.markDirty();
        QCOMPARE(spy.count(), 3);
        QCOMPARE(spy.last().at(0).toBool(), true);
        pm.markDirty(); // no change
        QCOMPARE(spy.count(), 3);

        pm.markClean();
        QCOMPARE(spy.count(), 4);
        QCOMPARE(spy.last().at(0).toBool(), false);
    }

    // ---- node BC assignment is undoable and consistent with other history ----

    // Replacing the project data (load, new project) rebuilds the initial conditions, but a clean project must never
    // flash dirty on the way: only the final state is published.
    void dirty_loadAndNewProjectOnCleanProject_neverReportDirty() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        pm.initialConditionData().setUniformHead(7.0);
        QByteArray bytes;
        {
            QDataStream out(&bytes, QIODevice::WriteOnly);
            Module::encodeProject(out, pm);
        }
        pm.markClean();

        QSignalSpy spy(&pm, &Module::ProjectManager::dirtyChanged);
        {
            QDataStream in(bytes);
            QVERIFY(loadBody(pm, in));
        }
        QVERIFY(!pm.isDirty());
        pm.newProject();
        QVERIFY(!pm.isDirty());
        for (const auto& args : spy) QVERIFY(!args.at(0).toBool());

        // From a dirty project the load still ends clean, with the one false transition.
        pm.markDirty();
        spy.clear();
        {
            QDataStream in(bytes);
            QVERIFY(loadBody(pm, in));
        }
        QCOMPARE(spy.count(), 1);
        QVERIFY(!spy.last().at(0).toBool());

        // Edits after the replacement are tracked again.
        pm.initialConditionData().setUniformHead(8.0);
        QVERIFY(pm.isDirty());
    }

    // Apply flux writes the stored uniform head and concentration, never a rounded spin box value.
    void applyUniformToAllNodes_usesStoredUniformValues() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1)); // 12 nodes
        auto& ic = pm.initialConditionData();
        ic.setUniformHead(123.456789);
        ic.setUniformConcentration(0.123456);
        ic.setNodeHead(2, 5.0); // an old override is replaced
        pm.markClean();

        QSignalSpy spy(&ic, &Model::InitialConditionData::initialConditionsChanged);
        QVERIFY(pm.applyUniformToAllNodes(1e-6, 2e-3));
        QCOMPARE(spy.count(), 1);
        QVERIFY(pm.isDirty());
        QCOMPARE(ic.overrideCount(), size_t(12));
        for (long n = 0; n < 12; ++n) {
            const Model::State s = ic.getNodeState(n);
            QCOMPARE(*s.head(), 123.456789);
            QCOMPARE(*s.flux(), 1e-6);
            QCOMPARE(*s.concentration(), 0.123456);
            QCOMPARE(*s.soluteFlux(), 2e-3);
        }
        QCOMPARE(ic.uniformHead(), 123.456789);
        QCOMPARE(ic.uniformConcentration(), 0.123456);

        QVERIFY(!pm.applyUniformToAllNodes(std::numeric_limits<double>::quiet_NaN(), 0.0)); // refused, nothing changes
        QCOMPARE(*ic.getNodeState(0).flux(), 1e-6);
    }

    // The node editor commits only what the user changed: untouched nodes gain no override, untouched fields of an
    // edited node keep inheriting the uniform value.
    void applyNodeInitialEdits_writesOnlyChangedFieldsAndIsAtomic() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1)); // 12 nodes
        auto& ic = pm.initialConditionData();
        ic.setUniformHead(10.0);
        Model::State existing;
        existing.setConcentration(3.0);
        QVERIFY(pm.setNodeInitialState(4, existing));
        pm.markClean();

        Model::State headOnly;
        headOnly.setHead(55.5);
        Model::State fluxOnly;
        fluxOnly.setFlux(0.25);
        QVERIFY(pm.applyNodeInitialEdits({{1, headOnly}, {4, headOnly}, {6, fluxOnly}}));
        QVERIFY(pm.isDirty());
        QCOMPARE(ic.overrideCount(), size_t(3)); // nodes 1, 4, 6 only
        QCOMPARE(*ic.getNodeState(1).head(), 55.5);
        QVERIFY(!ic.getNodeState(1).concentration().has_value()); // not written: still inherits the uniform value
        QVERIFY(!ic.hasNodeOverride(0));
        QCOMPARE(*ic.getNodeState(4).head(), 55.5);
        QCOMPARE(*ic.getNodeState(4).concentration(), 3.0); // existing override field kept
        QCOMPARE(*ic.getNodeState(6).flux(), 0.25);
        QCOMPARE(ic.getNodeHead(6), 10.0); // still inherits

        // One bad entry refuses the whole batch.
        Model::State bad;
        bad.setConcentration(-1.0);
        pm.markClean();
        QVERIFY(!pm.applyNodeInitialEdits({{2, headOnly}, {3, bad}}));
        QVERIFY(!pm.applyNodeInitialEdits({{2, headOnly}, {99, headOnly}}));
        QVERIFY(!ic.hasNodeOverride(2));
        QVERIFY(!pm.isDirty());

        // Re-applying the same edit is not a change.
        QVERIFY(pm.applyNodeInitialEdits({{1, headOnly}}));
        QVERIFY(!pm.isDirty());
    }

    // The three initial-condition commits each push one undoable command; undo and redo must restore exact values.
    void initialConditionCommits_areUndoable() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1)); // 12 nodes
        auto& ic = pm.initialConditionData();
        ic.setUniformHead(10.0);
        Model::State existing;
        existing.setConcentration(3.0);
        QVERIFY(pm.setNodeInitialState(4, existing));
        pm.undoStack()->clear();

        Model::State head;
        head.setHead(55.5);
        QVERIFY(pm.applyNodeInitialEdits({{4, head}}));
        QCOMPARE(*ic.getNodeState(4).head(), 55.5);
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(!ic.getNodeState(4).head().has_value());
        QCOMPARE(*ic.getNodeState(4).concentration(), 3.0);
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(*ic.getNodeState(4).head(), 55.5);

        QVERIFY(pm.applyUniformToAllNodes(0.25, 0.5));
        QCOMPARE(ic.overrideCount(), size_t(12));
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(ic.overrideCount(), size_t(1));
        QVERIFY(!ic.getNodeState(0).flux().has_value());
        QCOMPARE(*ic.getNodeState(4).head(), 55.5);
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(ic.overrideCount(), size_t(12));

        pm.undoStack()->clear();
        const auto headBefore = ic.getNodeState(0).head();
        QVERIFY(pm.replaceNodeInitialStates({{0, head}}));
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(ic.getNodeState(0).head() == headBefore);
        QVERIFY(!pm.replaceNodeInitialStates({{0, head}, {99, head}})); // refused, nothing pushed
        QVERIFY(ic.getNodeState(0).head() == headBefore);
    }

    void assignBC_isUndoable() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int x = pm.bcData().addBC(Model::BoundaryCondition("x", Model::BCType::Head));
        const int y = pm.bcData().addBC(Model::BoundaryCondition("y", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        const auto& nodes = pm.stressData().getStress(stressId)->nodeBCAssignments;

        QCOMPARE(pm.assignBCToNodes(x, {0, 1}), Module::BCEditResult::Changed);
        QCOMPARE(pm.undoStack()->count(), 1);
        QCOMPARE(pm.assignBCToNodes(y, {1, 2}), Module::BCEditResult::Changed); // overwrites node 1
        QCOMPARE(nodes, (std::map<long, int>{{0, x}, {1, y}, {2, y}}));

        pm.removeNodeAssignments({0});
        QCOMPARE(nodes, (std::map<long, int>{{1, y}, {2, y}}));

        pm.undoStack()->undo(); // clear
        QCOMPARE(nodes, (std::map<long, int>{{0, x}, {1, y}, {2, y}}));
        pm.undoStack()->undo(); // assign y: node 1 goes back to x, node 2 unassigned
        QCOMPARE(nodes, (std::map<long, int>{{0, x}, {1, x}}));
        pm.undoStack()->redo();
        QCOMPARE(nodes, (std::map<long, int>{{0, x}, {1, y}, {2, y}}));

        QCOMPARE(pm.assignBCToNodes(x, {9999}), Module::BCEditResult::Rejected);      // out of range: nothing pushed
        QCOMPARE(pm.undoStack()->count(), 3);
    }

    void gridUndo_keepsLaterNodeAssignmentsConsistent() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 2));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        const auto& nodes = pm.stressData().getStress(stressId)->nodeBCAssignments;

        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 2));
        QCOMPARE(pm.assignBCToNodes(bc, {0, 1}), Module::BCEditResult::Changed); // after the refine, in the new numbering

        pm.undoStack()->undo(); // the assignment first ...
        QVERIFY(nodes.empty());
        pm.undoStack()->undo(); // ... then the refine; nothing stale remains
        QVERIFY(nodes.empty());
        pm.undoStack()->redo();
        pm.undoStack()->redo();
        QCOMPARE(nodes, (std::map<long, int>{{0, bc}, {1, bc}}));
    }

    void stressAddRemove_clearsHistoryButStaysDirty() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 3.0}));
        QCOMPARE(pm.undoStack()->count(), 1);
        pm.markClean();

        const int id = pm.addStress(Model::Stress());
        QCOMPARE(pm.undoStack()->count(), 0); // a snapshot must not run against a changed stress list
        QVERIFY(pm.isDirty());

        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 2.0}));
        QCOMPARE(pm.undoStack()->count(), 1);
        QVERIFY(pm.removeStress(id));
        QCOMPARE(pm.undoStack()->count(), 0);
        QVERIFY(pm.isDirty());
        QVERIFY(!pm.removeStress(9999));
    }

    // History is cleared before the change is recorded: a dirty project must never report clean in between.
    void stressAddRemove_neverReportsCleanFromADirtyProject() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        pm.markClean();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 3.0})); // undoable and unsaved
        QVERIFY(pm.isDirty());

        QSignalSpy spy(&pm, &Module::ProjectManager::dirtyChanged);
        const int id = pm.addStress(Model::Stress());
        QVERIFY(pm.removeStress(id));
        QVERIFY(pm.isDirty());
        for (const auto& args : spy) QVERIFY(args.at(0).toBool());
    }

    // Coordinates are cumulative doubles: a width lost to rounding would build a zero-width cell.
    void spacing_unrepresentableAxisIsRefusedWithNoStateChange() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        pm.markClean();
        const std::vector<double> original = pm.gridData().xSpacing();
        QSignalSpy grid(&pm, &Module::ProjectManager::gridChanged);
        QSignalSpy dirty(&pm, &Module::ProjectManager::dirtyChanged);

        QVERIFY(!GridAxisEdit::apply(pm, 'X', {1e16, 1.0}, {1, 1}));
        QVERIFY(!GridAxisEdit::setSpacing(pm, 'X', {1e16, 1.0}));
        QVERIFY(!pm.createNewGrid(2, 1, 1, 1e308, 1.0, 1.0));   // overflows to infinity
        QVERIFY(!pm.createVariableGrid({1e16, 1.0}, {1.0}, {1.0}));
        QVERIFY(!pm.createVariableGrid({1.0, 1.0}, {1.0}, {1.0}, 1e16)); // widths below the origin's precision
        QCOMPARE(pm.gridData().xSpacing(), original);
        QCOMPARE(pm.undoStack()->count(), 0);
        QCOMPARE(grid.count(), 0);
        QCOMPARE(dirty.count(), 0);
        QVERIFY(!pm.isDirty());

        const std::vector<double> edited{1e6, 0.001};
        QVERIFY(GridAxisEdit::apply(pm, 'X', edited, {1, 1})); // plain double precision keeps these apart
        const vtkSmartPointer<vtkUnstructuredGrid> editedMesh = pm.gridData().grid();
        QVERIFY(!GridAxisEdit::apply(pm, 'X', {1e16, 1.0}, {1, 1}));
        QVERIFY(!pm.createVariableGrid({1e16, 1.0}, {1.0}, {1.0}));
        QCOMPARE(pm.gridData().xSpacing(), edited);
        QCOMPARE(pm.gridData().grid(), editedMesh.GetPointer());
        QCOMPARE(pm.undoStack()->count(), 1);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(pm.gridData().xSpacing(), original);
        QVERIFY(!pm.isDirty());
    }

    void removeBC_assignNewerThenUndoBoth() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int x = pm.bcData().addBC(Model::BoundaryCondition("x", Model::BCType::Head));
        const int y = pm.bcData().addBC(Model::BoundaryCondition("y", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        const auto& nodes = pm.stressData().getStress(stressId)->nodeBCAssignments;
        QCOMPARE(pm.assignBCToNodes(x, {3}), Module::BCEditResult::Changed);

        QVERIFY(pm.removeBC(x));
        QVERIFY(nodes.empty());
        QCOMPARE(pm.assignBCToNodes(y, {3}), Module::BCEditResult::Changed); // a node that used to carry x

        pm.undoStack()->undo(); // the y assignment
        QVERIFY(nodes.empty());
        pm.undoStack()->undo(); // the delete: x and its node come back
        QCOMPARE(nodes, (std::map<long, int>{{3, x}}));
        QVERIFY(pm.bcData().getBC(x));

        pm.undoStack()->redo();
        pm.undoStack()->redo();
        QCOMPARE(nodes, (std::map<long, int>{{3, y}}));
    }

    void removeBC_undoRestoresListPosition() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int a = pm.bcData().addBC(Model::BoundaryCondition("a", Model::BCType::Head));
        const int b = pm.bcData().addBC(Model::BoundaryCondition("b", Model::BCType::Head));
        const int c = pm.bcData().addBC(Model::BoundaryCondition("c", Model::BCType::Head));

        QVERIFY(pm.removeBC(b));
        pm.undoStack()->undo();
        const auto& all = pm.bcData().getAllBCs();
        QCOMPARE(all.size(), size_t(3));
        QCOMPARE(all[0].getId(), a);
        QCOMPARE(all[1].getId(), b);
        QCOMPARE(all[2].getId(), c);
    }

    void assignMaterial_undoEmitsOneSignal() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 3, 1));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3, 4, 5}, id));

        QSignalSpy cells(&pm.materialData(), &Model::MaterialData::materialAssignmentsChanged);
        QSignalSpy manager(&pm, &Module::ProjectManager::materialAssignmentsChanged);
        pm.undoStack()->undo();
        QCOMPARE(cells.count(), 0); // restored without a signal per cell
        QCOMPARE(manager.count(), 1);
    }

    void assignMaterial_redoEmitsOneManagerSignal() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 3, 1));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3, 4, 5}, id));
        pm.undoStack()->undo();

        QSignalSpy manager(&pm, &Module::ProjectManager::materialAssignmentsChanged);
        pm.undoStack()->redo();
        QCOMPARE(manager.count(), 1); // the one signal the window listens to
    }

    // ---- review fixes ----

    void createGrid_replacingGridClearsHistoryButStaysDirty() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 3.0}));
        pm.markClean();

        // The spacing snapshot holds 2 columns: undoing it on a 3-column grid would throw.
        QVERIFY(pm.createNewGrid(3, 2, 1, 1.0, 1.0, 1.0));
        QVERIFY(!pm.undoStack()->canUndo());
        QVERIFY(pm.isDirty());

        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 2.0, 3.0}));
        pm.markClean();
        QVERIFY(pm.createVariableGrid({1.0, 1.0}, {1.0, 1.0}, {1.0}));
        QVERIFY(!pm.undoStack()->canUndo());
        QVERIFY(pm.isDirty());
    }

    // #283: material add and update are undoable, so these expectations changed.
    void editMaterial_afterRefineKeepsPropertyStorageInSync() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 2));
        const int base = materialIdOf(pm, 0);
        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 2)); // 12 cells, all still on the base material
        QCOMPARE(materialIdOf(pm, 11), base);

        auto edited = *pm.materialData().getMaterial(base);
        edited.setProperty(Model::HydroProperty::Kx, 3.0e-3);
        QVERIFY(pm.updateMaterial(base, edited));
        QCOMPARE(pm.materialData().getMaterial(base)->getProperty(Model::HydroProperty::Kx).mean, 3.0e-3);
        QCOMPARE(kx(pm, 0), 3.0e-3);
        QCOMPARE(kx(pm, 11), 3.0e-3); // a refined cell beyond the base count

        pm.undoStack()->undo(); // the material edit
        pm.undoStack()->undo(); // back to 8 cells: the storage shrinks with the grid
        QVERIFY_THROWS_EXCEPTION(std::out_of_range, pm.getCellProperties(8));
    }

    // #283: material add and update are undoable, so these expectations changed.
    void loadFailure_leavesOpenProjectUntouched() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 3, 1));
        QVERIFY(pm.addMaterial(Model::MaterialDefinition(0, "other")) > 0);
        QByteArray bytes;
        {
            QDataStream out(&bytes, QIODevice::WriteOnly);
            Module::encodeProject(out, pm);
        }

        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.assignMaterialToCells({0}, sand));
        QVERIFY(pm.isDirty());

        const QByteArray truncated = bytes.left(bytes.size() - 8); // header and grid fine, settings cut off
        {
            QDataStream in(truncated);
            QVERIFY(!loadBody(pm, in));
        }
        QCOMPARE(pm.gridData().nx(), 2);
        QVERIFY(pm.materialData().getMaterial(sand) != nullptr);
        QCOMPARE(materialIdOf(pm, 0), sand);
        QCOMPARE(pm.undoStack()->count(), 2); // the material add and the assignment
        QVERIFY(pm.isDirty());

        {
            QDataStream in(bytes);
            QVERIFY(loadBody(pm, in));
        }
        QCOMPARE(pm.gridData().nx(), 3);
        QCOMPARE(pm.undoStack()->count(), 0);
        QVERIFY(!pm.isDirty());
    }

    void removeBC_signalsFireOnceAssignmentsAreInPlace() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        const auto& nodes = pm.stressData().getStress(stressId)->nodeBCAssignments;
        QCOMPARE(pm.assignBCToNodes(bc, {0, 1}), Module::BCEditResult::Changed);
        QVERIFY(pm.removeBC(bc));

        // A view refreshing on either signal must already see the final assignments.
        std::vector<size_t> seen;
        QObject receiver;
        const auto note = [&] { seen.push_back(nodes.size()); };
        QObject::connect(&pm.bcData(), &Model::BoundaryConditionData::bcsChanged, &receiver, note);
        QObject::connect(&pm, &Module::ProjectManager::bcAssignmentsChanged, &receiver, note);

        pm.undoStack()->undo();
        QVERIFY(!seen.empty());
        for (const size_t count : seen) QCOMPARE(count, size_t(2));

        seen.clear();
        pm.undoStack()->redo();
        QVERIFY(!seen.empty());
        for (const size_t count : seen) QCOMPARE(count, size_t(0));
    }

    void refineGrid_rejectsExcessiveMeshBeforeChangingTheProject() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 100, 100, 10));
        pm.markClean();
        const auto* mesh = pm.gridData().grid();
        QSignalSpy changed(&pm, &Module::ProjectManager::gridChanged);

        // 1,000,000 cells fit the cell limit, but the mesh would need 1,112,111 points.
        QVERIFY(!GridAxisEdit::refine(pm, 'X', 0, 99, 10));
        QCOMPARE(pm.gridData().grid(), mesh);
        QCOMPARE(pm.gridData().refinedNx(), 100);
        QCOMPARE(pm.undoStack()->count(), 0);
        QVERIFY(!pm.isDirty());
        QCOMPARE(changed.size(), 0);
    }

    void refineGrid_rejectedLevelLeavesGridUnchanged() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        constexpr int maxLevel = Module::ProjectManager::kMaxRefinementLevel;

        QVERIFY(!GridAxisEdit::refine(pm, 'X', 0, 0, static_cast<unsigned char>(maxLevel + 1)));
        QCOMPARE(int(pm.gridData().xRefinement()[0]), 0);
        QCOMPARE(pm.undoStack()->count(), 0);

        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, static_cast<unsigned char>(maxLevel)));
        QCOMPARE(int(pm.gridData().xRefinement()[0]), maxLevel);
    }
    void gridUndo_undoesMaterialEditsMadeAfterTheSnapshotFirst() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int base = materialIdOf(pm, 0);
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 3.0}));

        const double originalKx = kx(pm, 0);
        auto edited = *pm.materialData().getMaterial(base);
        edited.setProperty(Model::HydroProperty::Kx, 3.0e-3);
        QVERIFY(pm.updateMaterial(base, edited));
        QCOMPARE(kx(pm, 0), 3.0e-3);

        pm.undoStack()->undo(); // the material edit comes off first
        QCOMPARE(kx(pm, 0), originalKx); // #283: material edits are on the linear undo stack
        pm.undoStack()->undo(); // then the spacing
        QCOMPARE(kx(pm, 0), originalKx);
        pm.undoStack()->redo();
        pm.undoStack()->redo();
        QCOMPARE(kx(pm, 0), 3.0e-3);
        QCOMPARE(kx(pm, 3), 3.0e-3);
    }

    // #283: material add and update are undoable, so these expectations changed.
    void assignMaterialUndo_undoesMaterialEditsMadeAfterTheAssignmentFirst() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int base = materialIdOf(pm, 0);
        const double originalKx = kx(pm, 0);
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.assignMaterialToCells({0}, sand));

        auto edited = *pm.materialData().getMaterial(base);
        edited.setProperty(Model::HydroProperty::Kx, 3.0e-3);
        QVERIFY(pm.updateMaterial(base, edited));

        pm.undoStack()->undo(); // the material edit
        pm.undoStack()->undo(); // cell 0 returns to base, which has its original Kx again
        QCOMPARE(materialIdOf(pm, 0), base);
        QCOMPARE(kx(pm, 0), originalKx);
        pm.undoStack()->redo();
        pm.undoStack()->redo();
        QCOMPARE(materialIdOf(pm, 0), sand);
        QCOMPARE(kx(pm, 1), 3.0e-3); // cell 1 stayed on base
    }

    void assignMaterialRedo_recapturesAnOverrideEditedAfterUndo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        const int original = materialIdOf(pm, 0);
        const int replacement = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.assignMaterialToCells({0}, replacement));
        QVERIFY(pm.undoStack()->undo());

        constexpr auto property = Model::HydroProperty::Kx;
        CellEdit::setProperty(pm, 0, property, 0.125);
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(materialIdOf(pm, 0), replacement);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(materialIdOf(pm, 0), original);
        QCOMPARE(pm.getCellProperty(0, property), 0.125);
        QVERIFY(pm.gridData().cellPropertyMask(0).test(static_cast<size_t>(property)));
    }

    void refineGrid_recomputesPropertiesOfEveryRefinedCell() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 2));
        const int base = materialIdOf(pm, 0);
        auto edited = *pm.materialData().getMaterial(base);
        edited.setProperty(Model::HydroProperty::Kx, 3.0e-3);
        QVERIFY(pm.updateMaterial(base, edited));

        const auto before = pm.gridData().cellProperties();
        QVERIFY(Module::GridState::capture(pm).cellOverrides.empty());
        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 2)); // 12 cells
        const auto after = pm.gridData().cellProperties();
        QVERIFY(Module::GridState::capture(pm).cellOverrides.empty());
        const auto allKx = [&](const double expected) {
            for (long cell = 0; cell < 12; ++cell) {
                QCOMPARE(kx(pm, cell), expected);
            }
        };
        allKx(3.0e-3);
        pm.undoStack()->undo();
        QCOMPARE(kx(pm, 7), 3.0e-3);
        compareCellProperties(pm, before);
        pm.undoStack()->redo();
        allKx(3.0e-3);
        compareCellProperties(pm, after);
    }

    void freshProject_hasDefaultStressAndIsClean() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QCOMPARE(pm.stressData().getStressCount(), 1);
        QVERIFY(!pm.isDirty());
    }

    void loadWithUnseekableDevice_failsBeforeTouchingOpenProject() {
        struct SequentialDevice : QIODevice {
            QByteArray data;
            qint64 at = 0;
            bool isSequential() const override { return true; }
            qint64 readData(char* out, qint64 max) override {
                const qint64 n = std::min<qint64>(max, data.size() - at);
                if (n <= 0) return -1;
                memcpy(out, data.constData() + at, static_cast<size_t>(n));
                at += n;
                return n;
            }
            qint64 writeData(const char*, qint64) override { return -1; }
        };
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        QByteArray bytes;
        {
            QDataStream out(&bytes, QIODevice::WriteOnly);
            Module::encodeProject(out, pm);
        }
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        QCOMPARE(pm.undoStack()->count(), 1);

        SequentialDevice device;
        device.data = bytes;
        QVERIFY(device.open(QIODevice::ReadOnly));
        QDataStream in(&device);
        QVERIFY(!loadBody(pm, in));
        QCOMPARE(pm.undoStack()->count(), 1); // history untouched
    }

    void removeMaterial_editAfterUndoDropsTheRedoBranch() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.removeMaterial(sand));
        pm.undoStack()->undo();

        auto edited = *pm.materialData().getMaterial(sand);
        edited.setName("gravel");
        QVERIFY(pm.updateMaterial(sand, edited));
        QVERIFY(!pm.undoStack()->canRedo()); // the removal can no longer be redone

        pm.undoStack()->undo();
        QCOMPARE(pm.materialData().getMaterial(sand)->name(), std::string("sand"));
        pm.undoStack()->redo();
        QCOMPARE(pm.materialData().getMaterial(sand)->name(), std::string("gravel"));
    }

    // #283 gap: a material added after a removal, then the removal undone, keeps both ids apart.
    void removeMaterial_addAfterRemovalThenUndoRestoresBoth() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        auto* stack = pm.undoStack();
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        QVERIFY(pm.removeMaterial(sand));
        const int clay = pm.addMaterial(Model::MaterialDefinition(0, "clay"));
        QVERIFY(clay != sand);

        stack->undo(); // add clay
        stack->undo(); // remove sand
        QCOMPARE(pm.materialData().getMaterial(sand)->name(), std::string("sand"));
        QVERIFY(pm.materialData().getMaterial(clay) == nullptr);

        stack->redo();
        stack->redo();
        QVERIFY(pm.materialData().getMaterial(sand) == nullptr);
        QCOMPARE(pm.materialData().getMaterial(clay)->name(), std::string("clay"));
    }

    // #283 review: removing a random material drops its fields with it, and undo brings them back.
    void removeMaterial_randomFieldIsDroppedAndRestoredByUndo() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        constexpr auto kxProperty = Model::HydroProperty::Kx;
        Model::MaterialDefinition sand(0, "Sand");
        sand.setHomogeneous(false);
        sand.setProperty(kxProperty, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                        1.0, 1.0, 1.0, kxProperty));
        const int sandId = pm.addMaterial(sand);
        QVERIFY(pm.materialData().setCachedRandomFields({{sandId, kxProperty, {0.1, 0.2, 0.3, 0.4}}}));
        const auto original = pm.materialData().cachedRandomFields();
        QCOMPARE(original.size(), size_t(1));

        QVERIFY(pm.removeMaterial(sandId));
        QVERIFY(pm.materialData().cachedRandomFields().empty()); // no field for a material that no longer exists

        pm.undoStack()->undo();
        QCOMPARE(pm.materialData().cachedRandomFields().size(), size_t(1));
        QCOMPARE(pm.materialData().cachedRandomFields().front().values, original.front().values);

        pm.undoStack()->redo();
        QVERIFY(pm.materialData().cachedRandomFields().empty());
    }

    // #283 review: a material re-insert or removal that cannot apply drops its command instead of duplicating
    // the id or dereferencing a missing material. The data is changed behind the stack's back to force it.
    void materialCommand_inapplicableReinsertOrRemovalDropsTheCommand() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        auto* stack = pm.undoStack();
        const auto copiesOf = [&](const int id) {
            return std::ranges::count_if(pm.materialData().getAllMaterials(),
                                         [id](const auto& m) { return m.id() == id; });
        };

        // Add redo: the id is already back
        stack->clear();
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "silt"));
        const auto silt = *pm.materialData().getMaterial(sand);
        stack->undo();
        pm.materialData().directAddMaterial(silt);
        stack->redo();
        QCOMPARE(copiesOf(sand), 1);
        QCOMPARE(stack->count(), 0);

        // Remove undo: the id is already back
        stack->clear();
        QVERIFY(pm.removeMaterial(sand));
        pm.materialData().directAddMaterial(silt);
        stack->undo();
        QCOMPARE(copiesOf(sand), 1);
        QCOMPARE(stack->count(), 0);

        // Remove redo: the material is already gone
        stack->clear();
        QVERIFY(pm.removeMaterial(sand));
        stack->undo();
        QVERIFY(pm.materialData().removeMaterial(sand));
        stack->redo();
        QCOMPARE(stack->count(), 0);
        QVERIFY(!stack->canUndo());
    }

    // #283: updateBC is undoable, so an edit after the undo drops the removal's redo and the edit undoes alone.
    void removeBC_editAfterUndoDropsTheRedoBranch() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QVERIFY(pm.removeBC(bc));
        pm.undoStack()->undo();

        auto edited = *pm.bcData().getBC(bc);
        edited.setName("h2");
        QVERIFY(pm.updateBC(bc, edited));
        QVERIFY(!pm.undoStack()->canRedo());

        pm.undoStack()->undo();
        QCOMPARE(pm.bcData().getBC(bc)->getName(), std::string("h"));
    }

    // #283 gap: a BC added after a removal, then the removal undone, keeps both ids apart (mirrors the material case).
    void removeBC_addAfterRemovalThenUndoRestoresBoth() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        auto* stack = pm.undoStack();
        const int head = pm.addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QVERIFY(pm.removeBC(head));
        const int flux = pm.addBC(Model::BoundaryCondition("q", Model::BCType::Flux));
        QVERIFY(flux != head);

        stack->undo(); // add flux
        stack->undo(); // remove head
        QCOMPARE(pm.bcData().getBC(head)->getName(), std::string("h"));
        QVERIFY(pm.bcData().getBC(flux) == nullptr);

        stack->redo();
        stack->redo();
        QVERIFY(pm.bcData().getBC(head) == nullptr);
        QCOMPARE(pm.bcData().getBC(flux)->getName(), std::string("q"));
    }

    void gridUndo_keepsAManualCellPropertyOnAnAssignedCell() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const double derived = kx(pm, 1);
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 9.9e-3);
        QVERIFY(derived != 9.9e-3);

        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 3.0}));
        pm.undoStack()->undo();
        QCOMPARE(kx(pm, 0), 9.9e-3); // the override came back
        QCOMPARE(kx(pm, 1), derived); // the rest follows the material
        pm.undoStack()->redo();
        QCOMPARE(kx(pm, 0), 9.9e-3);
    }

    void assignMaterialUndo_keepsAManualCellPropertyOnTheOldMaterial() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int base = materialIdOf(pm, 0);
        const int sand = pm.addMaterial(Model::MaterialDefinition(0, "sand"));
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Kx, 9.9e-3);

        QVERIFY(pm.assignMaterialToCells({0}, sand));
        pm.undoStack()->undo();
        QCOMPARE(materialIdOf(pm, 0), base);
        QCOMPARE(kx(pm, 0), 9.9e-3);
    }

    void refineGrid_childrenOfAnUnassignedCellDoNotTakeAnotherCellsProperties() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1)); // one row: cells 0 and 1
        Model::MaterialDefinition mat(0, "sand");
        mat.setProperty(Model::HydroProperty::Kx, 7.5e-4);
        const int sand = pm.addMaterial(mat);
        QVERIFY(pm.assignMaterialToCells({0}, 0)); // Not Used
        QVERIFY(pm.assignMaterialToCells({1}, sand));
        const double notUsedKx = kx(pm, 0);
        QVERIFY(notUsedKx != 7.5e-4);

        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2)); // cell 0 -> cells 0,1; cell 1 -> cell 2
        const auto check = [&] {
            QCOMPARE(materialIdOf(pm, 1), 0);
            QCOMPARE(kx(pm, 0), notUsedKx);
            QCOMPARE(kx(pm, 1), notUsedKx);
            QCOMPARE(kx(pm, 2), 7.5e-4);
        };
        check();
        pm.undoStack()->undo();
        QCOMPARE(kx(pm, 0), notUsedKx);
        QCOMPARE(kx(pm, 1), 7.5e-4);
        pm.undoStack()->redo();
        check();
    }
    void resplitYLayer_preservesCellDataAndCarriesALiveEditThroughHistory() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 3));
        using Model::HydroProperty;
        Model::MaterialDefinition sand(0, "sand");
        sand.setProperty(HydroProperty::Kx, 2.0);
        const int sandId = pm.addMaterial(sand);
        Model::MaterialDefinition clay(0, "clay");
        clay.setProperty(HydroProperty::Kx, 3.0);
        const int clayId = pm.addMaterial(clay);
        QVERIFY(pm.assignMaterialToCells({6, 10}, sandId));
        QVERIFY(pm.assignMaterialToCells({7}, clayId));
        CellEdit::setProperty(pm, 10, HydroProperty::Kx, 8.0); // same row and column, next Z layer

        QVERIFY(GridAxisEdit::refine(pm, 'Y', 1, 1, 2));
        QCOMPARE(materialIdOf(pm, 8), sandId);
        QCOMPARE(kx(pm, 8), 2.0);
        CellEdit::setProperty(pm, 10, HydroProperty::Kx, 6.0); // second sand child on the middle Z layer
        CellEdit::setProperty(pm, 11, HydroProperty::Kx, 3.0); // explicit even though it equals clay's Kx

        QVERIFY(GridAxisEdit::refine(pm, 'Y', 1, 1, 3));
        const auto checkResplit = [&](double lastSandKx) {
            // On the middle Z layer the three new rows draw from old rows 0, 0, 1 of the split.
            for (const long cell : {10L, 12L, 14L}) {
                QCOMPARE(materialIdOf(pm, cell), sandId);
                QCOMPARE(materialIdOf(pm, cell + 1), clayId);
                QCOMPARE(kx(pm, cell + 1), 3.0);
            }
            QCOMPARE(kx(pm, 10), 2.0);
            QCOMPARE(kx(pm, 12), 2.0);
            QCOMPARE(kx(pm, 14), lastSandKx);
            QVERIFY(pm.gridData().cellPropertyMask(14).test(static_cast<size_t>(HydroProperty::Kx)));
            QVERIFY(pm.gridData().cellPropertyMask(15).test(static_cast<size_t>(HydroProperty::Kx)));
            QVERIFY(pm.gridData().cellPropertyMask(13).none());
            QCOMPARE(kx(pm, 20), 8.0);
        };
        checkResplit(6.0);

        CellEdit::setProperty(pm, 12, HydroProperty::Kx, 9.0);
        QVERIFY(pm.undoStack()->undo());
        // Undo takes the first two of the three rows, so the edit lands on the second old sand child.
        QCOMPARE(materialIdOf(pm, 10), sandId);
        QCOMPARE(kx(pm, 8), 2.0);
        QCOMPARE(kx(pm, 10), 9.0);
        QVERIFY(pm.gridData().cellPropertyMask(10).test(static_cast<size_t>(HydroProperty::Kx)));
        QCOMPARE(kx(pm, 11), 3.0);
        QVERIFY(pm.gridData().cellPropertyMask(11).test(static_cast<size_t>(HydroProperty::Kx)));
        QCOMPARE(kx(pm, 16), 8.0);
        QVERIFY(pm.undoStack()->redo());
        checkResplit(9.0);
    }

    void assignMaterial_refinedChildrenUseBaseSamples() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        Model::MaterialDefinition random(0, "random");
        const int material = pm.addMaterial(random);
        random.setHomogeneous(false);
        random.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        QVERIFY(pm.updateMaterial(material, random));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 3, 2));

        const double first = pm.materialData().getCellProperties(0, material, false).getValue(Model::HydroProperty::Kx);
        const double last = pm.materialData().getCellProperties(3, material, false).getValue(Model::HydroProperty::Kx);
        QVERIFY(first != last);
        QVERIFY(pm.assignMaterialToCells({1, 7}, material));
        QCOMPARE(kx(pm, 1), first);
        QCOMPARE(kx(pm, 7), last);
        const int history = pm.undoStack()->count();
        QVERIFY(pm.assignMaterialToCells({1, 7}, material));
        QCOMPARE(pm.undoStack()->count(), history);
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(kx(pm, 1), first);
        QCOMPARE(kx(pm, 7), last);
    }

    void spacingEdit_regeneratesRandomFieldsAndKeepsManualValues() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        Model::MaterialDefinition material(0, "random");
        const int id = pm.addMaterial(material);
        material.setHomogeneous(false);
        material.setProperty(Model::HydroProperty::Kx,
            Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                               Model::HydroProperty::Kx));
        QVERIFY(pm.updateMaterial(id, material));
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3}, id));
        CellEdit::setProperty(pm, 1, Model::HydroProperty::Kx, 42.0);
        auto manual = pm.getCellProperties(2);
        auto& manualKx = manual[Model::HydroProperty::Kx];
        manualKx.variance = 0.25;
        manualKx.seed = 77;
        manualKx.covarianceType = Model::CovarianceType::Gaussian;
        manualKx.correlationScaleX = 3.0;
        manualKx.property = Model::HydroProperty::Kx;
        CellEdit::setProperties(pm, 2, manual);
        const auto verifyManual = [&]() {
            const auto actual = pm.getCellProperties(2)[Model::HydroProperty::Kx];
            QCOMPARE(actual.mean, manualKx.mean);
            QCOMPARE(actual.variance, manualKx.variance);
            QCOMPARE(actual.seed, manualKx.seed);
            QCOMPARE(actual.covarianceType, manualKx.covarianceType);
            QCOMPARE(actual.correlationScaleX, manualKx.correlationScaleX);
            QVERIFY(actual.property == manualKx.property);
        };
        const double original = kx(pm, 0);
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0, 1.0, 1.0}));
        const double changed = kx(pm, 0);
        QVERIFY(original != changed);
        QCOMPARE(kx(pm, 1), 42.0);
        verifyManual();
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(kx(pm, 0), original);
        QCOMPARE(kx(pm, 1), 42.0);
        verifyManual();
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(kx(pm, 0), changed);
        QCOMPARE(kx(pm, 1), 42.0);
        verifyManual();
    }

    // #283: material add and update are undoable, so these expectations changed.
    void assignMaterialUndo_refinedChildReturnsToMaterialSample() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        const auto randomMaterial = [](double mean) {
            Model::MaterialDefinition material(0, "random");
            material.setHomogeneous(false);
            material.setProperty(Model::HydroProperty::Kx,
                Model::RandomValue(mean, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                   Model::HydroProperty::Kx));
            return material;
        };
        const int original = pm.addMaterial(Model::MaterialDefinition(0, "random"));
        QVERIFY(pm.updateMaterial(original, randomMaterial(1e-3)));
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3}, original));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        QCOMPARE(kx(pm, 1), kx(pm, 0));
        const double originalSample = kx(pm, 0);
        const int replacement = pm.addMaterial(Model::MaterialDefinition(0, "replacement"));
        QVERIFY(pm.assignMaterialToCells({1}, replacement));
        QVERIFY(pm.updateMaterial(original, randomMaterial(5e-3)));
        const double currentSample = kx(pm, 0);
        QVERIFY(pm.undoStack()->undo()); // the material edit
        QVERIFY(pm.undoStack()->undo()); // the replacement assignment
        QCOMPARE(kx(pm, 0), originalSample);
        QCOMPARE(kx(pm, 1), originalSample);
        QVERIFY(pm.undoStack()->redo());
        QVERIFY(pm.undoStack()->redo());
        QCOMPARE(kx(pm, 0), currentSample);
        QCOMPARE(materialIdOf(pm, 1), replacement);
    }

    void refineGridRedo_inheritedRandomFieldSampleFollowsMaterialEdit() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        const auto randomKx = [](const double mean) {
            Model::MaterialDefinition mat(0, "random");
            mat.setHomogeneous(false);
            mat.setProperty(Model::HydroProperty::Kx,
                            Model::RandomValue(mean, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                               Model::HydroProperty::Kx));
            return mat;
        };
        Model::MaterialDefinition plain(0, "random");
        const int rf = pm.addMaterial(plain);
        QVERIFY(pm.updateMaterial(rf, randomKx(1e-3))); // homogeneous -> random: generates the base-grid field
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3}, rf));
        QVERIFY(kx(pm, 0) != kx(pm, 1)); // the field varies cell to cell
        const double sampleBefore = kx(pm, 0);
        const int historyBefore = pm.undoStack()->count();
        QSignalSpy assignmentsChanged(&pm, &Module::ProjectManager::materialAssignmentsChanged);
        QVERIFY(pm.assignMaterialToCells({0}, rf));
        QCOMPARE(kx(pm, 0), sampleBefore);
        QCOMPARE(pm.undoStack()->count(), historyBefore);
        QCOMPARE(assignmentsChanged.count(), 0);

        const auto before = pm.gridData().cellProperties();
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2)); // cell 0 -> cells 0,1: both inherit cell 0's sample
        const auto after = pm.gridData().cellProperties();
        QCOMPARE(kx(pm, 1), kx(pm, 0));
        QVERIFY(pm.undoStack()->undo());
        compareCellProperties(pm, before);
        QVERIFY(pm.undoStack()->redo());
        compareCellProperties(pm, after);
        QVERIFY(pm.updateMaterial(rf, randomKx(5e-3))); // new mean, same field parameters
        const double sample = kx(pm, 0); // cell 0's index is the same before and after refinement
        QCOMPARE(kx(pm, 1), sample);

        pm.undoStack()->undo();
        pm.undoStack()->redo();
        // A child's derived value is its parent's, so redo rebuilds it from the current material, not the stale sample
        QCOMPARE(kx(pm, 1), sample);
        QCOMPARE(kx(pm, 0), sample);

        Module::resetCellsToMaterial(pm.gridData(), pm.materialData(), Model::ModelSettings{},
                                     std::views::iota(0L, pm.gridData().cellPropertyCount())); // forward model
        QCOMPARE(kx(pm, 1), kx(pm, 0));
        const auto refreshed = pm.gridData().cellProperties();
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 3));
        const auto resplit = pm.gridData().cellProperties();
        QVERIFY(pm.undoStack()->undo());
        compareCellProperties(pm, refreshed);
        QVERIFY(pm.undoStack()->redo());
        compareCellProperties(pm, resplit);
    }

    // Timing guard, not a benchmark: the bound is ~100x the expected cost, so only a per-cell axis rescan
    // (O(cells x layers), the old behaviour) can trip it, not a slow CI machine. Refine undo/redo is the path
    // that snapshots every cell and maps it through the base-cell map; a spacing edit no longer does.
    void gridRefine_largeGridUndoRedoStaysFast() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 60, 60, 4));
        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 2)); // refined axis: exercises the non-identity base-cell map
        const double before = kx(pm, 0);

        QElapsedTimer timer;
        timer.start();
        pm.undoStack()->undo();
        pm.undoStack()->redo();
        QVERIFY2(timer.elapsed() < 2000, qPrintable(QString("took %1 ms").arg(timer.elapsed())));
        QCOMPARE(kx(pm, 0), before);
        QCOMPARE(kx(pm, 60L * 60L * 5 - 1), before); // last refined cell, same default properties
    }

    void gridRefine_uniformMaterialRetainsLittleHistory() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 100, 100, 50));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        pm.undoStack()->clear();
        const std::vector<double> spacing(100, 1.0);
        std::vector<unsigned char> levels(100, 1);
        levels[0] = 3;
        QVERIFY(GridAxisEdit::apply(pm, 'X', spacing, levels));
        const auto* command = dynamic_cast<const Module::GridEditCommand*>(pm.undoStack()->command(0));
        QVERIFY(command);
        const auto bytes = command->retainedSnapshotBytes();
        qInfo() << "Retained refinement snapshot bytes:" << bytes;
        QVERIFY(bytes < 4 * 1024 * 1024);
    }

    // The undo snapshot holds a copy of the random fields, so the byte budget must see them.
    void gridEdit_retainedSnapshotBytesCountRandomFields() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        const auto kx = Model::HydroProperty::Kx;
        Model::MaterialDefinition sand(0, "Sand");
        sand.setHomogeneous(false);
        sand.setProperty(kx, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0, kx));
        const int sandId = pm.addMaterial(sand);
        constexpr size_t count = 1000000;
        QVERIFY(pm.materialData().setCachedRandomFields({{sandId, kx, std::vector<double>(count, 0.5)}}));
        pm.undoStack()->clear();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0}));
        const auto* command = dynamic_cast<const Module::GridEditCommand*>(pm.undoStack()->command(0));
        QVERIFY(command);
        const auto bytes = command->retainedSnapshotBytes();
        QVERIFY2(bytes >= count * sizeof(double), qPrintable(QString("retained %1 bytes").arg(bytes)));
    }

    // Alternating one layer between splits keeps every node (none are discarded), so history must not copy
    // the node maps: 50 commands x 2 full maps of ~1M overrides would exhaust memory.
    void gridRefine_alternatingSplitsDoNotRetainNodeOverrides() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 98, 98, 98));
        auto& ic = pm.initialConditionData();
        auto data = ic.serialize();
        Model::State state;
        state.setHead(9.0);
        constexpr long count = 99L * 99L * 99L;
        for (long id = 0; id < count; ++id) data.nodeOverrides[id] = state;
        ic.deserialize(data);
        const std::vector<double> spacing(98, 1.0);
        std::vector<unsigned char> levels(98, 1);
        size_t total = 0;
        for (int i = 0; i < 6; ++i) {
            levels[0] = static_cast<unsigned char>(i % 2 ? 3 : 2);
            QVERIFY(GridAxisEdit::apply(pm, 'X', spacing, levels));
            const auto* command = dynamic_cast<const Module::GridEditCommand*>(
                pm.undoStack()->command(pm.undoStack()->count() - 1));
            QVERIFY(command);
            total += command->retainedSnapshotBytes();
        }
        QVERIFY2(total < 8 * 1024 * 1024, qPrintable(QString("retained %1 bytes").arg(total)));
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->redo());
        QVERIFY(ic.overrideCount() > 0);
    }

    // Commands past the stack index are discarded by the next push, so they must not push the history over budget:
    // the applied command and the new edit fit, and must both stay undoable.
    void gridEdit_redoEntriesDoNotCountAgainstTheUndoByteBudget() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        for (int i = 0; i < 3; ++i) {
            QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0 + (i + 1) * 0.5, 1.0}));
        }
        size_t total = 0;
        for (int c = 0; c < pm.undoStack()->count(); ++c) {
            total += static_cast<const Module::GridEditCommand*>(pm.undoStack()->command(c))->retainedSnapshotBytes();
        }
        // Three commands plus the new one pass this budget; one applied command plus the new one stay inside it.
        pm.setUndoByteBudget(total * 3 / 4 + total / 12);
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(pm.undoStack()->index(), 1);
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {5.0, 1.0}));
        QCOMPARE(pm.undoStack()->count(), 2); // the applied command was kept, the redo ones were discarded
    }

    // Dense overrides rebuilt between edits: every refinement discards them all, so each command keeps a full
    // map. The history must stay inside the byte budget (the newest edit is always kept).
    void gridRefine_denseDiscardsStayInsideTheUndoByteBudget() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 20, 20, 20));
        constexpr size_t budget = 3 * 1024 * 1024;
        pm.setUndoByteBudget(budget);
        auto& ic = pm.initialConditionData();
        Model::State state;
        state.setHead(9.0);
        const std::vector<double> spacing(20, 1.0);
        for (int i = 0; i < 12; ++i) {
            auto data = ic.serialize();
            for (long id = 0; id < 21L * 21L * 21L; ++id) data.nodeOverrides[id] = state;
            ic.deserialize(data);
            // Every layer: 2 <-> 3 splits drop the old interior nodes.
            std::vector<unsigned char> levels(20, static_cast<unsigned char>(i % 2 ? 3 : 2));
            QVERIFY(GridAxisEdit::apply(pm, 'X', spacing, levels));
            size_t retained = 0;
            for (int c = 0; c < pm.undoStack()->count(); ++c) {
                if (const auto* grid = dynamic_cast<const Module::GridEditCommand*>(pm.undoStack()->command(c))) {
                    retained += grid->retainedSnapshotBytes();
                }
            }
            QVERIFY2(retained <= budget || pm.undoStack()->count() == 1, qPrintable(QString("retained %1").arg(retained)));
            QVERIFY(pm.undoStack()->count() >= 1);
            QVERIFY(pm.isDirty());
        }
        QVERIFY(pm.undoStack()->count() < 12); // history was trimmed at least once
        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->redo());
    }

    // Every member of the replaceable state is populated, then two grid edits are undone and redone: each member
    // must come back exactly. The imported random field is not regenerable from its seed, so a snapshot that does
    // not carry the fields loses it.
    void gridEditUndoRedo_restoresEveryReplaceableMember() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        constexpr auto kxProperty = Model::HydroProperty::Kx;
        Model::MaterialDefinition sand(0, "Sand");
        sand.setHomogeneous(false);
        sand.setProperty(kxProperty, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                        1.0, 1.0, 1.0, kxProperty));
        const int sandId = pm.addMaterial(sand);
        QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3}, sandId));
        QVERIFY(pm.materialData().setCachedRandomFields({{sandId, kxProperty, {0.1, 0.2, 0.3, 0.4}}}));
        CellEdit::setProperty(pm, 2, kxProperty, 42.0);
        const int firstStress = pm.stressData().getAllStresses().front().id;
        const int secondStress = pm.addStress(Model::Stress());
        const int bc = pm.addBC(Model::BoundaryCondition("Fixed head", Model::BCType::Head));
        for (const int stress : {firstStress, secondStress}) {
            pm.stressData().setCurrentStress(stress);
            QCOMPARE(pm.assignBCToNodes(bc, {stress == firstStress ? 1L : 2L}), Module::BCEditResult::Changed);
        }
        QVERIFY(pm.initialConditionData().setNodeHead(3, 52.0));

        struct Observed {
            std::vector<Model::HydroPropertySet> properties;
            Model::CellPropertyMasks masks;
            std::unordered_map<long, int> assignments;
            std::vector<double> kxField;
            std::map<int, std::map<long, int>> bc;
            double head3;
        };
        const auto observe = [&] {
            Observed seen{pm.gridData().cellProperties(), pm.gridData().cellPropertyMasks(),
                          pm.materialData().getAllCellAssignments(), {}, pm.nodeSnapshot().bc, 0.0};
            for (const auto& field : pm.materialData().cachedRandomFields()) {
                if (field.materialId == sandId && field.property == kxProperty) seen.kxField = field.values;
            }
            seen.head3 = pm.initialConditionData().getNodeHead(3);
            return seen;
        };
        const auto check = [&](const Observed& expected) {
            const auto actual = observe();
            compareCellProperties(pm, expected.properties);
            QVERIFY(actual.masks == expected.masks);
            QVERIFY(actual.assignments == expected.assignments);
            QCOMPARE(actual.kxField, expected.kxField);
            QVERIFY(actual.bc == expected.bc);
            QCOMPARE(actual.head3, expected.head3);
        };

        const auto original = observe();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0, 1.0, 1.0}));
        QVERIFY(observe().kxField != original.kxField);
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));
        const auto edited = observe();

        QVERIFY(pm.undoStack()->undo());
        QVERIFY(pm.undoStack()->undo());
        check(original);
        QVERIFY(pm.undoStack()->redo());
        QVERIFY(pm.undoStack()->redo());
        check(edited);
    }

    // One list of the Project's replaceable members; both paths are judged against it.
    void gridReplaceAndGridEditCommit_agreeOnEveryReplaceableMember() {
        auto& pm = Module::ProjectManager::instance();
        constexpr auto kx = Model::HydroProperty::Kx;
        struct Members {
            bool manualProperty, randomField, bc[2], override;
        };
        const auto populate = [&] {
            QVERIFY(newUnitGrid(pm, 4, 1, 1));
            Model::MaterialDefinition sand(0, "Sand");
            sand.setHomogeneous(false);
            sand.setProperty(kx, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0, kx));
            const int sandId = pm.addMaterial(sand);
            QVERIFY(pm.assignMaterialToCells({0, 1, 2, 3}, sandId));
            QVERIFY(pm.materialData().setCachedRandomFields({{sandId, kx, {0.1, 0.2, 0.3, 0.4}}}));
            CellEdit::setProperty(pm, 2, kx, 42.0);
            const int first = pm.stressData().getAllStresses().front().id;
            const int second = pm.addStress(Model::Stress());
            const int bc = pm.addBC(Model::BoundaryCondition("Fixed head", Model::BCType::Head));
            for (const int stress : {first, second}) {
                pm.stressData().setCurrentStress(stress);
                QCOMPARE(pm.assignBCToNodes(bc, {1L}), Module::BCEditResult::Changed);
            }
            QVERIFY(pm.initialConditionData().setNodeHead(3, 52.0));
            QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0, 1.0, 1.0}));
        };
        const auto observe = [&] {
            Members seen{};
            seen.manualProperty = pm.gridData().cellPropertyMask(2)[static_cast<int>(kx)];
            seen.randomField = !pm.materialData().cachedRandomFields().empty();
            const auto snapshot = pm.nodeSnapshot();
            const auto& stresses = pm.stressData().getAllStresses();
            for (size_t i = 0; i < 2; ++i) seen.bc[i] = snapshot.bc.contains(stresses[i].id);
            seen.override = !snapshot.overrides.empty();
            return seen;
        };

        populate();
        const auto committed = observe();
        QVERIFY2(committed.manualProperty, "commit dropped the manual property mask");
        QVERIFY2(committed.randomField, "commit dropped the random fields");
        QVERIFY2(committed.bc[0] && committed.bc[1], "commit dropped a stress's BC assignments");
        QVERIFY2(committed.override, "commit dropped the initial-condition overrides");

        QVERIFY(pm.createNewGrid(4, 1, 1, 1.0, 1.0, 1.0));
        const auto replaced = observe();
        QVERIFY2(!replaced.manualProperty, "manual property mask survived replace");
        QVERIFY2(!replaced.randomField, "random fields survived replace");
        QVERIFY2(!replaced.bc[0] && !replaced.bc[1], "BC assignments survived replace");
        QVERIFY2(!replaced.override, "initial-condition overrides survived replace");
        QVERIFY2(pm.gridData().cellPropertyMask(2).none(), "cell masks survived replace");
        for (const auto& [cell, material] : pm.materialData().getAllCellAssignments()) {
            QCOMPARE(material, Model::MaterialData::kDefaultMaterialId);
        }
    }

    // Load replaces every member of the replaceable state, clears history, and leaves the Project clean.
    void load_capturesAndRestoresEveryReplaceableMember() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(populateEveryMember(pm) >= 0);
        const auto saved = observeEveryMember(pm);
        QVERIFY(!saved.fields.empty() && !saved.bc.empty() && saved.masks.size() > 0);
        QByteArray bytes;
        {
            QDataStream out(&bytes, QIODevice::WriteOnly);
            Module::encodeProject(out, pm);
        }

        // A different Project, with history, is what the load replaces.
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 2.0, 1.0, 1.0));
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        QVERIFY(pm.isDirty());

        QDataStream in(&bytes, QIODevice::ReadOnly);
        QVERIFY(loadBody(pm, in));
        compareObserved(pm, saved);
        QCOMPARE(pm.undoStack()->count(), 0);
        QVERIFY(!pm.isDirty());
        QVERIFY(pm.assignMaterialToCells({1}, 0));
        QVERIFY(pm.isDirty());
    }

    void load_failedOpenLeavesEveryMemberUntouched() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(populateEveryMember(pm) >= 0);
        QByteArray bytes;
        {
            QDataStream out(&bytes, QIODevice::WriteOnly);
            Module::encodeProject(out, pm);
        }
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Ky, 7.0);
        const auto before = observeEveryMember(pm);
        const int undoCount = pm.undoStack()->count();
        const bool dirty = pm.isDirty();

        bytes.truncate(bytes.size() / 2);
        QDataStream in(&bytes, QIODevice::ReadOnly);
        QVERIFY(!loadBody(pm, in));
        compareObserved(pm, before);
        QCOMPARE(pm.undoStack()->count(), undoCount);
        QCOMPARE(pm.isDirty(), dirty);
    }

    // A new Project is what a fresh one is: nothing populated survives it.
    void newProject_resetsEveryReplaceableMember() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        const auto fresh = observeEveryMember(pm);

        QVERIFY(populateEveryMember(pm) >= 0);
        QVERIFY(pm.isDirty());
        QVERIFY(pm.undoStack()->count() > 0);
        QVERIFY(newUnitGrid(pm, 4, 1, 1));
        compareObserved(pm, fresh);
        QVERIFY(pm.initialConditionData().overrideCount() == 0);
        QVERIFY(pm.materialData().cachedRandomFields().empty());
        QVERIFY(pm.nodeSnapshot().bc.empty());
        pm.newProject();
        QCOMPARE(pm.undoStack()->count(), 0);
        QVERIFY(!pm.isDirty());
        QCOMPARE(pm.gridData().cellPropertyCount(), 0);
        QVERIFY(pm.gridData().cellPropertyMasks().empty());
        QVERIFY(pm.materialData().getAllCellAssignments().empty());
    }

    void gridRefine_restoresManualPropertiesAndUnassignedDefaultsExactly() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 4, 2, 1));
        const int base = materialIdOf(pm, 0);
        Model::MaterialDefinition sand(0, "sand");
        sand.setProperty(Model::HydroProperty::Kx, 8.0e-3);
        const int sandId = pm.addMaterial(sand);
        using Model::HydroProperty;
        QVERIFY(pm.assignMaterialToCells({7}, sandId));
        QVERIFY(pm.assignMaterialToCells({1, 2}, 0));
        // An override identical to sand still belongs to the assigned base material.
        CellEdit::setProperties(pm, 0, pm.getCellProperties(7));
        auto custom = Model::HydroPropertySet();
        custom.setRandom(HydroProperty::Kx, 0.013, 0.2, 4, Model::CovarianceType::Gaussian, 1.0, 1.0, 1.0);
        custom.setValue(HydroProperty::Diffusion, -0.0);
        CellEdit::setProperties(pm, 1, custom);
        CellEdit::setProperties(pm, 2, Model::HydroPropertySet());
        auto& ic = pm.initialConditionData();
        ic.setNodeHead(7, 52.0);

        const auto before = pm.gridData().cellProperties();
        QVERIFY(GridAxisEdit::apply(pm, 'X', {1.0, 1.0, 1.0, 1.0}, {2, 1, 1, 1}));
        const auto after = pm.gridData().cellProperties();
        QCOMPARE(after.size(), size_t(10));
        QCOMPARE(materialIdOf(pm, 1), base);
        QCOMPARE(materialIdOf(pm, 2), 0);
        QCOMPARE(materialIdOf(pm, 9), sandId);
        QCOMPARE(ic.getNodeHead(9), 52.0);

        QVERIFY(pm.undoStack()->undo());
        compareCellProperties(pm, before);
        QCOMPARE(materialIdOf(pm, 0), base);
        QCOMPARE(materialIdOf(pm, 1), 0);
        QCOMPARE(materialIdOf(pm, 7), sandId);
        QCOMPARE(ic.getNodeHead(7), 52.0);
        CellEdit::setProperty(pm, 0, HydroProperty::Kx, 0.7); // off-history cell edit of the state being left
        auto editedAfter = after;
        editedAfter[0].setValue(HydroProperty::Kx, 0.7);
        editedAfter[1].setValue(HydroProperty::Kx, 0.7);
        QVERIFY(pm.undoStack()->redo());
        compareCellProperties(pm, editedAfter);
        QCOMPARE(ic.getNodeHead(9), 52.0);
        QVERIFY(pm.undoStack()->undo());
        auto editedBefore = before;
        editedBefore[0].setValue(HydroProperty::Kx, 0.7);
        compareCellProperties(pm, editedBefore);
    }

    // A random override on an assigned cell that keeps the material's mean differs only in variance and seed: undo
    // must still restore it rather than the material's deterministic value.
    void gridRefine_undoKeepsRandomOverrideWithTheMaterialMean() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        using Model::HydroProperty;
        QVERIFY(materialIdOf(pm, 0) != 0);
        auto props = pm.getCellProperties(0);
        props.setRandom(HydroProperty::Kx, props.getValue(HydroProperty::Kx), 0.2, 4,
                        Model::CovarianceType::Gaussian, 1.0, 1.0, 1.0);
        CellEdit::setProperties(pm, 0, props);
        const auto before = pm.gridData().cellProperties();
        QVERIFY(GridAxisEdit::apply(pm, 'X', {1.0, 1.0}, {2, 1}));
        QVERIFY(pm.undoStack()->undo());
        compareCellProperties(pm, before);
    }

    void assignMaterial_undoKeepsRandomOverrideWithTheMaterialMean() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        const int original = materialIdOf(pm, 0);
        QVERIFY(original != 0);
        const int replacement = pm.addMaterial(Model::MaterialDefinition(0, "Replacement"));
        auto props = pm.getCellProperties(0);
        using Model::HydroProperty;
        props.setRandom(HydroProperty::Kx, props.getValue(HydroProperty::Kx), 0.2, 4,
                        Model::CovarianceType::Gaussian, 1.0, 1.0, 1.0);
        CellEdit::setProperties(pm, 0, props);
        const auto before = pm.gridData().cellProperties();

        QVERIFY(pm.assignMaterialToCells({0}, replacement));
        QCOMPARE(materialIdOf(pm, 0), replacement);
        QVERIFY(pm.undoStack()->undo());
        QCOMPARE(materialIdOf(pm, 0), original);
        compareCellProperties(pm, before);
    }

    void gridRefine_failureAtCommitKeepsModelAndHistory() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 1));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QCOMPARE(pm.assignBCToNodes(bc, {1}), Module::BCEditResult::Changed);
        pm.initialConditionData().setNodeHead(1, 42.0);
        QVERIFY(GridAxisEdit::apply(pm, 'X', {2.0, 1.0}, {2, 1}));
        pm.markClean();
        QSignalSpy gridChanged(&pm, &Module::ProjectManager::gridChanged);
        QSignalSpy materialChanged(&pm, &Module::ProjectManager::materialAssignmentsChanged);
        QSignalSpy bcChanged(&pm, &Module::ProjectManager::bcAssignmentsChanged);
        QSignalSpy dirtyChanged(&pm, &Module::ProjectManager::dirtyChanged);
        QSignalSpy indexChanged(pm.undoStack(), &QUndoStack::indexChanged);

        const auto expectUnchanged = [&](auto action) {
            const auto* mesh = pm.gridData().grid();
            const auto spacing = pm.gridData().xSpacing();
            const auto refinement = pm.gridData().xRefinement();
            const auto properties = pm.gridData().cellProperties();
            const auto materials = pm.materialData().getAllCellAssignments();
            const auto nodes = pm.nodeSnapshot();
            const int index = pm.undoStack()->index();
            const int count = pm.undoStack()->count();
            const bool dirty = pm.isDirty();
            gridChanged.clear();
            materialChanged.clear();
            bcChanged.clear();
            dirtyChanged.clear();
            indexChanged.clear();
            QScopedValueRollback probe(pm.gridEditCommitProbe_, +[] { throw std::bad_alloc(); });
            QVERIFY(!action());
            QCOMPARE(pm.gridData().grid(), mesh);
            QCOMPARE(pm.gridData().xSpacing(), spacing);
            QCOMPARE(pm.gridData().xRefinement(), refinement);
            compareCellProperties(pm, properties);
            QVERIFY(pm.materialData().getAllCellAssignments() == materials);
            QVERIFY(pm.nodeSnapshot().bc == nodes.bc);
            QCOMPARE(pm.initialConditionData().overrideCount(), nodes.overrides.size());
            for (const auto& [id, state] : nodes.overrides) {
                QCOMPARE(pm.initialConditionData().getNodeHead(id), *state.head());
            }
            QCOMPARE(pm.undoStack()->index(), index);
            QCOMPARE(pm.undoStack()->count(), count);
            QCOMPARE(pm.isDirty(), dirty);
            QCOMPARE(gridChanged.count() + materialChanged.count() + bcChanged.count() + dirtyChanged.count(), 0);
            QCOMPARE(indexChanged.count(), 0);
        };
        expectUnchanged([&] { return pm.undoStack()->undo(); });
        QVERIFY(pm.undoStack()->undo());
        expectUnchanged([&] { return pm.undoStack()->redo(); });
        expectUnchanged([&] { return GridAxisEdit::apply(pm, 'X', {3.0, 1.0}, {3, 1}); });
        QVERIFY(pm.undoStack()->redo()); // the failed replacement left the redo branch intact
        QVERIFY(!pm.isDirty());
    }

    void gridSpacing_snapshotHoldsNoPerCellData() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 3, 2, 2));
        const auto light = Module::GridState::capture(pm, false);
        QVERIFY(light.cellOverrides.empty());
        QVERIFY(light.materialAssignments.empty());
        QCOMPARE(light.spacing[0].size(), size_t(3));

        // Undo/redo of a spacing edit restores spacing and leaves cell data as it was
        const double before = kx(pm, 0);
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 2.0, 3.0}));
        pm.undoStack()->undo();
        QCOMPARE(pm.gridData().xSpacing(), (std::vector<double>{1.0, 1.0, 1.0}));
        pm.undoStack()->redo();
        QCOMPARE(pm.gridData().xSpacing(), (std::vector<double>{1.0, 2.0, 3.0}));
        QCOMPARE(kx(pm, 0), before);
    }

    void undoLimit_droppedCleanStateKeepsProjectDirty() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QCOMPARE(pm.undoStack()->undoLimit(), Module::ProjectManager::kUndoLimit);
        pm.markClean();
        QVERIFY(!pm.isDirty());

        // Push past the limit so the saved state's command falls off the bottom of the stack
        for (int i = 0; i < Module::ProjectManager::kUndoLimit + 5; ++i) {
            QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0 + i % 2, 1.0}));
        }
        QCOMPARE(pm.undoStack()->count(), Module::ProjectManager::kUndoLimit);
        while (pm.undoStack()->canUndo()) pm.undoStack()->undo();
        QVERIFY(pm.isDirty()); // the oldest undo is not the saved state any more

        // Within the limit the clean state is still found
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0}));
        pm.markClean();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {3.0, 1.0}));
        QVERIFY(pm.isDirty());
        pm.undoStack()->undo();
        QVERIFY(!pm.isDirty());
    }

    void refinedDims_followRefinementLevels() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 3));
        QCOMPARE(pm.gridData().refinedNx(), 2);
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 3));
        QVERIFY(GridAxisEdit::refine(pm, 'Z', 1, 1, 2));
        QCOMPARE(pm.gridData().refinedNx(), 4);
        QCOMPARE(pm.gridData().refinedNy(), 1);
        QCOMPARE(pm.gridData().refinedNz(), 4);
        QCOMPARE(pm.gridData().grid()->GetNumberOfCells(), vtkIdType(4 * 1 * 4));
    }

    // ---- eighteenth review ----

    // Non-finite spacing is refused by every spacing entry point: no state change, no undo step, no signal.
    void spacing_nonFiniteIsRefusedEverywhere() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        pm.markClean();
        const auto xBefore = pm.gridData().xSpacing();
        QSignalSpy gridSpy(&pm, &Module::ProjectManager::gridChanged);
        QSignalSpy dirtySpy(&pm, &Module::ProjectManager::dirtyChanged);

        const double inf = std::numeric_limits<double>::infinity();
        const double nan = std::numeric_limits<double>::quiet_NaN();
        for (const double bad : {inf, nan}) {
            QVERIFY(!GridAxisEdit::apply(pm, 'X', {1.0, bad}, {1, 1}));
            QVERIFY(!GridAxisEdit::setSpacing(pm, 'X', {bad, 1.0}));
            QVERIFY(!pm.createNewGrid(2, 1, 1, bad, 1.0, 1.0));
            QVERIFY(!pm.createVariableGrid({1.0, bad}, {1.0}, {1.0}));
        }
        QCOMPARE(pm.gridData().xSpacing(), xBefore);
        QCOMPARE(pm.undoStack()->count(), 0);
        QVERIFY(!pm.isDirty());
        QCOMPARE(gridSpy.count(), 0);
        QCOMPARE(dirtySpy.count(), 0);
    }

    // A batch carries every supported field; none may be dropped, and a batch that merges nothing is a no-op.
    void applyNodeInitialEdits_keepsPressureHeadAndWaterContent() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        auto& ic = pm.initialConditionData();
        pm.markClean();

        Model::State water;
        water.setWaterContent(0.25);
        Model::State pressure;
        pressure.setPressureHead(-3.5);
        QVERIFY(pm.applyNodeInitialEdits({{1, water}, {2, pressure}}));
        QVERIFY(pm.isDirty());
        QCOMPARE(ic.getNodeState(1).waterContent().value_or(-1), 0.25);
        QCOMPARE(ic.getNodeState(2).pressureHead().value_or(0), -3.5);

        // Empty edits change nothing: no override, no signal, no dirty.
        pm.markClean();
        QSignalSpy icSpy(&ic, &Model::InitialConditionData::initialConditionsChanged);
        QSignalSpy dirtySpy(&pm, &Module::ProjectManager::dirtyChanged);
        QVERIFY(pm.applyNodeInitialEdits({{5, Model::State()}}));
        QVERIFY(!ic.hasNodeOverride(5));
        QCOMPARE(icSpy.count(), 0);
        QCOMPARE(dirtySpy.count(), 0);
        QVERIFY(!pm.isDirty());
    }

    void dirty_replacingDirtyGridNeverReportsClean_data() {
        gridReplacement_resetsGridDataAndKeepsProjectDefinitions_data();
    }

    // Replacing a dirty grid is one transition at most: the history reset must not publish a clean project first.
    void dirty_replacingDirtyGridNeverReportsClean() {
        QFETCH(bool, variable);
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        const auto replaceGrid = [&] {
            return variable ? pm.createVariableGrid({1.0, 2.0, 1.0}, {1.0}, {1.0})
                            : pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0);
        };

        pm.markClean();
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 3.0})); // the only source of dirtiness: an undo command
        QVERIFY(pm.isDirty());

        QSignalSpy spy(&pm, &Module::ProjectManager::dirtyChanged);
        QVERIFY(replaceGrid());
        QVERIFY(pm.isDirty());
        for (const auto& args : spy) QVERIFY(args.at(0).toBool());
        QVERIFY(spy.count() <= 1);

        // From a clean project it publishes the final (dirty) state once.
        pm.markClean();
        spy.clear();
        QVERIFY(replaceGrid());
        QCOMPARE(spy.count(), 1);
        QVERIFY(spy.last().at(0).toBool());
    }

    void replacementAndRebuild_keepUnevenGridCoordinatesAtNonzeroOrigin() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 1, 1, 1));
        QVERIFY(pm.createVariableGrid({6.0, 5.0}, {8.0, 3.0}, {9.0, 4.0}, 10.0, -20.0, 30.0));

        const auto replacement = pm.gridData().grid();
        QCOMPARE(replacement->GetNumberOfCells(), vtkIdType(8));
        QCOMPARE(replacement->GetPoint(13)[0], 16.0);
        QCOMPARE(replacement->GetPoint(13)[1], -12.0);
        QCOMPARE(replacement->GetPoint(13)[2], 39.0);

        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 3));
        QVERIFY(GridAxisEdit::refine(pm, 'Y', 0, 0, 2));
        QVERIFY(GridAxisEdit::refine(pm, 'Z', 0, 0, 3));
        const vtkSmartPointer<vtkUnstructuredGrid> refined = pm.gridData().grid();
        QVERIFY(pm.rebuildGrid());

        const auto rebuilt = pm.gridData().grid();
        QVERIFY(rebuilt);
        QVERIFY(rebuilt != refined.GetPointer());
        QCOMPARE(rebuilt->GetNumberOfCells(), vtkIdType(48));
        // X varies fastest, with five points per row and twenty per layer.
        for (const auto& [id, x, y, z] : std::array<std::tuple<vtkIdType, double, double, double>, 4>{{
                 {0, 10.0, -20.0, 30.0},
                 {26, 12.0, -16.0, 33.0},
                 {73, 16.0, -12.0, 39.0},
                 {99, 21.0, -9.0, 43.0},
             }}) {
            const double* point = rebuilt->GetPoint(id);
            QCOMPARE(point[0], x);
            QCOMPARE(point[1], y);
            QCOMPARE(point[2], z);
        }
    }

    // One coordinate generator serves validation and construction: what createNewGrid accepts is what gets built.
    void createNewGrid_lastCoordinateNeverOverflows() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        if (pm.createNewGrid(6, 1, 1, 2.9961552247705263e307, 1.0, 1.0)) { // 6*dx overflows, repeated addition does not
            double b[6];
            pm.gridData().grid()->GetBounds(b);
            QVERIFY(std::isfinite(b[1]));
        }
    }

    // A refused grid says why, so the GUI can show the reason instead of a generic failure.
    void createNewGrid_refusalNamesTheCellLimit() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        std::string reason;
        QVERIFY(!pm.createNewGrid(500, 500, 200, 1.0, 1.0, 1.0, &reason)); // 50,000,000 cells
        QVERIFY2(reason.find("1,000,000") != std::string::npos, reason.c_str());
        QVERIFY(!pm.gridData().isInitialized());
    }

    void createVariableGrid_refusalNamesTheBadSpacing() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        std::string reason;
        QVERIFY(!pm.createVariableGrid({-1.0, 2.0}, {1.0}, {1.0}, 0.0, 0.0, 0.0, &reason));
        QVERIFY2(reason.find("positive") != std::string::npos, reason.c_str());
    }

    void refineGridCells_refusesCollapsedMidpointWithoutStateChange() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({1e16, 2.0}, {1.0}, {1.0}));
        pm.markClean();
        QSignalSpy grid(&pm, &Module::ProjectManager::gridChanged);
        QSignalSpy dirty(&pm, &Module::ProjectManager::dirtyChanged);

        QVERIFY(!GridAxisEdit::refine(pm, 'X', 1, 1, 2)); // 1e16 + 1 rounds onto a neighbour: a zero-width cell
        QCOMPARE(pm.undoStack()->count(), 0);
        QCOMPARE(grid.count(), 0);
        QCOMPARE(dirty.count(), 0);
        QVERIFY(!pm.isDirty());
        QCOMPARE(pm.gridData().getTotalCellsWithRefinement(), 2);
    }

    void refineGridCells_keepsBaseBoundaryExact() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({1e16, 6.0}, {1.0}, {1.0}));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 1, 1, 2));
        double b[6];
        pm.gridData().grid()->GetBounds(b);
        QVERIFY(b[1] == 1e16 + 6.0); // exact (QCOMPARE is fuzzy); 3 added twice would have rounded to 1e16 + 8
        double previous = -1.0;
        for (vtkIdType i = 0; i < 3; ++i) { // nodes along X: base boundaries and the interior point
            const double x = pm.gridData().grid()->GetPoint(i)[0];
            QVERIFY(x > previous);
            previous = x;
        }
    }

    // 1e16 + 2 exists in the 3-split and the 4-split, but not as a subdivision fraction of either: it must still follow.
    void refineGrid_coincidentNodesKeepAssignments_undoRedo() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({8.0}, {1.0}, {1.0}, 1e16)); // X: 1e16 and 1e16 + 8
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 3)); // X: 1e16, 1e16 + 2, 1e16 + 6, 1e16 + 8 after rounding
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        pm.stressData().getStress(stressId)->nodeBCAssignments = {{1, bc}};
        auto& ic = pm.initialConditionData();
        ic.setNodeHead(1, 33.0);

        const auto expectKept = [&] {
            QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, (std::map<long, int>{{1, bc}}));
            QVERIFY(ic.hasNodeOverride(1));
            QCOMPARE(ic.getNodeHead(1), 33.0);
        };
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 4)); // 1e16 + 2 is node 1 in both numberings
        expectKept();
        pm.undoStack()->undo(); // 3 splits again
        expectKept();
        pm.undoStack()->redo(); // 4 splits
        expectKept();
    }

    // [0, 8e307] split in four: 3 * 8e307 overflows if the width is multiplied before the fraction is applied.
    void refineGridCells_splitsWideLayerWithoutOverflow() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({8e307}, {1.0}, {1.0}));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 4));
        double previous = -std::numeric_limits<double>::infinity();
        for (vtkIdType i = 0; i < 5; ++i) { // base boundaries and three interior points
            const double x = pm.gridData().grid()->GetPoint(i)[0];
            QVERIFY(std::isfinite(x));
            QVERIFY(x > previous);
            previous = x;
        }
        QCOMPARE(previous, 8e307); // the base endpoint stays exact
    }

    // Equivalent fractions give bit-identical coordinates: 1/2 and 3/6 are the same point, so the assignment follows.
    void refineGrid_equivalentFractionsKeepAssignments_undoRedo() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({1.0}, {1.0}, {1.0}, 1.0)); // X: 1 and 2
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 2));                // X: 1, 1.5, 2
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        pm.stressData().getStress(stressId)->nodeBCAssignments = {{1, bc}};
        auto& ic = pm.initialConditionData();
        ic.setNodeHead(1, 33.0);

        const auto expectAt = [&](const long node) {
            QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, (std::map<long, int>{{node, bc}}));
            QVERIFY(ic.hasNodeOverride(node));
            QCOMPARE(ic.getNodeHead(node), 33.0);
        };
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 6)); // 1.5 is node 3 of 7
        expectAt(3);
        pm.undoStack()->undo();
        expectAt(1);
        pm.undoStack()->redo();
        expectAt(3);
    }

    // Repeated addition would land on the endpoint (1e16 + 12) before the last part; k/n interpolation does not.
    void refineGridCells_acceptsWideOffsetLayerInFour() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({12.0}, {1.0}, {1.0}, 1e16));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 4));
        double previous = -1.0;
        for (vtkIdType i = 0; i < 5; ++i) {
            const double x = pm.gridData().grid()->GetPoint(i)[0];
            QVERIFY(x > previous);
            previous = x;
        }
        QVERIFY(previous == 1e16 + 12.0);
    }

    // The matching strategy is per base layer: layer 1 keeps its endpoints, so its node pairs by coordinate even
    // though layer 2's width changes in the same Apply.
    void applyAxisEdit_unchangedLayerKeepsAssignmentsWhileAnotherLayerChanges() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({8.0, 8.0}, {1.0}, {1.0}, 1e16));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 0, 0, 3)); // X: 1e16, +2, +6, +8, +16; node 1 is 1e16 + 2
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        pm.stressData().getStress(stressId)->nodeBCAssignments = {{1, bc}, {3, bc}};
        auto& ic = pm.initialConditionData();
        ic.setNodeHead(1, 33.0);

        const auto expectGrid = [&](const std::vector<double>& offsets, const long layerBoundary) {
            auto* mesh = pm.gridData().grid();
            QCOMPARE(mesh->GetNumberOfPoints(), static_cast<vtkIdType>(4 * offsets.size()));
            for (size_t i = 0; i < offsets.size(); ++i) {
                QVERIFY(mesh->GetPoint(static_cast<vtkIdType>(i))[0] - 1e16 == offsets[i]);
            }
            QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments,
                     (std::map<long, int>{{1, bc}, {layerBoundary, bc}}));
            QVERIFY(ic.hasNodeOverride(1));
            QCOMPARE(ic.getNodeHead(1), 33.0);
            QCOMPARE(ic.overrideCount(), 1);
        };
        expectGrid({0, 2, 6, 8, 16}, 3);
        QVERIFY(GridAxisEdit::apply(pm, 'X', {8.0, 10.0}, {4, 1})); // 1e16 + 2 exists in the 4-split too
        expectGrid({0, 2, 4, 6, 8, 18}, 4);
        QVERIFY(pm.undoStack()->undo());
        expectGrid({0, 2, 6, 8, 16}, 3);
        QVERIFY(pm.undoStack()->redo());
        expectGrid({0, 2, 4, 6, 8, 18}, 4);
    }

    // A layer whose width changes has no coordinate to match: its nodes follow by subdivision fraction.
    void applyAxisEdit_changedLayerFollowsFractionMap() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({8.0, 8.0}, {1.0}, {1.0}));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 1, 1, 2)); // X: 0, 8, 12, 16; node 2 is the midpoint of layer 2
        pm.initialConditionData().setNodeHead(2, 44.0);

        QVERIFY(GridAxisEdit::apply(pm, 'X', {8.0, 10.0}, {1, 4})); // midpoint moves to 13 and is node 3 of 0, 8, 10.5, 13, ...
        QVERIFY(pm.initialConditionData().hasNodeOverride(3));
        QVERIFY(!pm.initialConditionData().hasNodeOverride(2));
        pm.undoStack()->undo();
        QVERIFY(pm.initialConditionData().hasNodeOverride(2));
        pm.undoStack()->redo();
        QVERIFY(pm.initialConditionData().hasNodeOverride(3));
    }

    // Spacing and refinement in one Apply: the second layer goes 8 -> 10 wide and 4 -> 2 splits. Mid-Apply it would
    // be 4 wide with 4 splits, where its quarter-point rounds onto the midpoint; the midpoint must follow by fraction.
    void applyAxisEdit_spacingAndRefinementKeepMidpointAssignment() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createVariableGrid({8.0, 8.0}, {1.0}, {1.0}, 1e16));
        QVERIFY(GridAxisEdit::refine(pm, 'X', 1, 1, 4)); // X: 1e16, +8, +10, +12, +14, +16; node 3 is the midpoint
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        const int stressId = pm.addStress(Model::Stress());
        pm.stressData().setCurrentStress(stressId);
        pm.stressData().getStress(stressId)->nodeBCAssignments = {{3, bc}};
        auto& ic = pm.initialConditionData();
        ic.setNodeHead(3, 44.0);
        pm.markClean();

        const auto expectAt = [&](const long node) {
            QCOMPARE(pm.stressData().getStress(stressId)->nodeBCAssignments, (std::map<long, int>{{node, bc}}));
            QVERIFY(ic.hasNodeOverride(node));
            QCOMPARE(ic.getNodeHead(node), 44.0);
            QCOMPARE(ic.overrideCount(), 1);
        };
        QVERIFY(GridAxisEdit::apply(pm, 'X', {10.0, 4.0}, {2, 2})); // final X: 1e16, +5, +10, +12, +14; midpoint is node 3
        expectAt(3);
        pm.undoStack()->undo();
        QVERIFY(!pm.isDirty());
        expectAt(3); // the exact pre-edit assignment, back on the original 4-split midpoint
        pm.undoStack()->redo();
        expectAt(3);
    }

    void assignMaterialToNoCells_leavesRedoDirtyAndUndoCount() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 2, 2));
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        pm.undoStack()->undo(); // redo is now available
        pm.markClean();
        const int count = pm.undoStack()->count();

        QVERIFY(!pm.assignMaterialToCells({}, 0));
        QVERIFY(pm.undoStack()->canRedo());
        QCOMPARE(pm.undoStack()->count(), count);
        QVERIFY(!pm.isDirty());
    }

    // MainWindow connects to these objects by pointer: File -> New must reset them in place, or the listeners go dead.
    void newProject_keepsDataObjectsAndTheirSignals() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QSignalSpy bcs(&pm.bcData(), &Model::BoundaryConditionData::bcsChanged);
        QSignalSpy stresses(&pm.stressData(), &Model::StressData::stressesChanged);
        QSignalSpy wells(&pm.wellData(), &Model::WellData::wellsChanged);
        QSignalSpy hard(&pm.hardData(), &Model::HardData::hardDataChanged);

        pm.newProject();
        bcs.clear();
        stresses.clear();
        wells.clear();
        hard.clear();
        pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        QCOMPARE(bcs.count(), 1);
        QCOMPARE(pm.bcData().getAllBCs().size(), size_t(1));
        QCOMPARE(pm.bcData().getAllBCs().front().getId(), 1); // ids restart with the new project
        pm.addStress(Model::Stress());
        QCOMPARE(stresses.count(), 1);
        pm.wellData().addWell(Model::WellDefinition());
        QCOMPARE(wells.count(), 1);
        pm.hardData().addDataPoint(Model::HardDataPoint());
        QCOMPARE(hard.count(), 1);
    }

    // Load must keep the same objects too: MainWindow's Property View and well listeners are connected to them.
    void load_keepsGridAndWellObjectsAndTheirSignals() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        Model::WellDefinition well;
        well.setName("W");
        QVERIFY(pm.addWell(well) >= 0);
        QTemporaryDir dir;
        const QString path = dir.filePath("keep.vsp");
        QVERIFY(Module::saveProjectFile(path, QByteArray()).ok());

        const Model::GridData* grid = &pm.gridData();
        const Model::WellData* wells = &pm.wellData();
        QSignalSpy wellSpy(wells, &Model::WellData::wellsChanged);
        QVERIFY(Module::loadProjectFile(path).ok());
        QCOMPARE(&pm.gridData(), grid);
        QCOMPARE(&pm.wellData(), wells);
        QCOMPARE(wellSpy.count(), 0); // the load is silent
        QCOMPARE(pm.wellData().getAllWells().size(), size_t(1));

        pm.wellData().addWell(Model::WellDefinition());
        QCOMPARE(wellSpy.count(), 1);
    }

    // ---- Project replaced: one notification once the state and Dirty status are final ----

private:
    struct ReplacedObservation {
        int count{0};
        bool dirtyAtEmit{false};
        bool dirtyChangedPublished{true};
        Observed members;
    };

    // String-based so a Module without the signal fails here (isValid) instead of failing to compile.
    static ReplacedObservation observeReplacement(Module::ProjectManager& pm, const std::function<void()>& action,
                                                  const std::function<void()>& onEmit = {}) {
        ReplacedObservation result;
        QSignalSpy replaced(&pm, SIGNAL(projectReplaced()));
        QSignalSpy dirty(&pm, &Module::ProjectManager::dirtyChanged);
        ReplacedProbe probe;
        probe.fire = [&] {
            if (onEmit) onEmit();
            result.dirtyAtEmit = pm.isDirty();
            result.dirtyChangedPublished = dirty.count() == 0 || dirty.last().at(0).toBool() == pm.isDirty();
            result.members = observeEveryMember(pm);
        };
        QObject::connect(&pm, SIGNAL(projectReplaced()), &probe, SLOT(run()));
        action();
        result.count = replaced.isValid() ? int(replaced.count()) : -1;
        return result;
    }

private slots:
    void projectReplaced_loadNotifiesOnceWithFinalStateAndClean() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(populateEveryMember(pm) >= 0);
        const auto saved = observeEveryMember(pm);
        QByteArray bytes;
        {
            QDataStream out(&bytes, QIODevice::WriteOnly);
            Module::encodeProject(out, pm);
        }
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 1, 1, 2.0, 1.0, 1.0));
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        QVERIFY(pm.isDirty());

        const auto seen = observeReplacement(pm, [&] {
            QDataStream in(&bytes, QIODevice::ReadOnly);
            QVERIFY(loadBody(pm, in));
        });
        QCOMPARE(seen.count, 1);
        QVERIFY(!seen.dirtyAtEmit);
        QVERIFY(seen.dirtyChangedPublished);
        QVERIFY(!pm.isDirty());
        compareObserved(pm, saved);
        QCOMPARE(seen.members.fields.size(), saved.fields.size());
        QCOMPARE(seen.members.bc.size(), saved.bc.size());
        QCOMPARE(seen.members.masks.size(), saved.masks.size());

        QSignalSpy later(&pm, SIGNAL(projectReplaced()));
        QVERIFY(pm.assignMaterialToCells({1}, 0)); // an edit after open is an edit, not a replacement
        QVERIFY(pm.isDirty());
        QCOMPARE(later.count(), 0);
    }

    void newProject_resetsModelSettingsToDefaults() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::ModelSettings inverse;
        inverse.setModelType(Model::ModelSettings::ModelType::Inverse);
        inverse.setTitle("old project");
        pm.updateModelSettings(inverse);

        pm.newProject();

        QCOMPARE(pm.modelSettings().modelType(), Model::ModelSettings().modelType());
        QCOMPARE(pm.modelSettings().title(), Model::ModelSettings().title());
    }

    void projectReplaced_failedOpenNotifiesNothingAndChangesNothing() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(populateEveryMember(pm) >= 0);
        QByteArray bytes;
        {
            QDataStream out(&bytes, QIODevice::WriteOnly);
            Module::encodeProject(out, pm);
        }
        CellEdit::setProperty(pm, 0, Model::HydroProperty::Ky, 7.0);
        const auto before = observeEveryMember(pm);
        const bool dirty = pm.isDirty();

        const auto seen = observeReplacement(pm, [&] {
            QByteArray truncated = bytes.left(bytes.size() / 2);
            QDataStream in(&truncated, QIODevice::ReadOnly);
            QVERIFY(!loadBody(pm, in));
        });
        QCOMPARE(seen.count, 0);
        compareObserved(pm, before);
        QCOMPARE(pm.isDirty(), dirty);
    }

    void projectReplaced_newProjectNotifiesOnceWithFinalStateAndClean() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(populateEveryMember(pm) >= 0);
        QVERIFY(pm.isDirty());
        pm.newProject();
        const auto fresh = observeEveryMember(pm);
        QVERIFY(populateEveryMember(pm) >= 0);

        const auto seen = observeReplacement(pm, [&] { pm.newProject(); });
        QCOMPARE(seen.count, 1);
        QVERIFY(!seen.dirtyAtEmit);
        QVERIFY(seen.dirtyChangedPublished);
        QVERIFY(!pm.isDirty());
        QCOMPARE(seen.members.fields.size(), fresh.fields.size());
        QCOMPARE(seen.members.bc.size(), fresh.bc.size());
        QCOMPARE(seen.members.masks.size(), fresh.masks.size());
    }

    void projectReplaced_gridReplacementNotifiesOnceWithFinalStateAndDirty() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QVERIFY(pm.assignMaterialToCells({0}, 0));
        QSignalSpy grid(&pm, &Module::ProjectManager::gridChanged);

        int cellsAtEmit = -1;
        const auto seen = observeReplacement(
            pm, [&] { QVERIFY(pm.createNewGrid(3, 2, 1, 1.0, 1.0, 1.0)); },
            [&] { cellsAtEmit = pm.gridData().totalCells(); });
        QCOMPARE(seen.count, 1);
        QCOMPARE(cellsAtEmit, 6);
        QVERIFY(seen.dirtyAtEmit); // a grid replacement is a non-undoable edit
        QVERIFY(seen.dirtyChangedPublished);
        QVERIFY(pm.isDirty());
        QCOMPARE(pm.undoStack()->count(), 0);
    }

    // Load guards its notification: a listener that throws must not turn a committed replacement into a failure.
    void projectReplaced_gridReplacementSurvivesThrowingListener() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        ReplacedProbe thrower;
        thrower.fire = [] { throw std::runtime_error("listener failed"); };
        QObject::connect(&pm, SIGNAL(projectReplaced()), &thrower, SLOT(run()));

        bool created = false;
        bool escaped = false;
        try {
            created = pm.createNewGrid(3, 2, 1, 1.0, 1.0, 1.0);
        } catch (...) {
            escaped = true;
        }
        QObject::disconnect(&pm, SIGNAL(projectReplaced()), &thrower, SLOT(run()));
        QVERIFY2(!escaped, "a projectReplaced listener's exception escaped replaceGrid");
        QVERIFY(created);
        QCOMPARE(pm.gridData().totalCells(), 6);
    }

    // A history-clearing edit publishes its final dirty state after the change is committed: a throwing dirtyChanged
    // listener must not turn the committed edit into a failure (or terminate from a destructor).
    void historyClearingEdit_survivesThrowingDirtyListener() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        pm.markClean();
        ReplacedProbe thrower;
        thrower.fire = [] { throw std::runtime_error("listener failed"); };
        QObject::connect(&pm, SIGNAL(dirtyChanged(bool)), &thrower, SLOT(run()));

        int stressId = -1;
        bool escaped = false;
        try {
            stressId = pm.addStress(Model::Stress());
        } catch (...) {
            escaped = true;
        }
        QObject::disconnect(&pm, SIGNAL(dirtyChanged(bool)), &thrower, SLOT(run()));
        QVERIFY2(!escaped, "a dirtyChanged listener's exception escaped a history-clearing edit");
        QVERIFY(stressId >= 0);
        QVERIFY(pm.isDirty());
        QCOMPARE(pm.undoStack()->count(), 0);
    }

    // Dropping a non-empty history emits the undo stack's signals; a throwing listener must not fail the edit.
    void historyClearingEdit_survivesThrowingUndoListener() {
        auto& pm = Module::ProjectManager::instance();
        QVERIFY(newUnitGrid(pm, 2, 1, 1));
        QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {2.0, 1.0}));
        QVERIFY(pm.undoStack()->canUndo());
        ReplacedProbe thrower;
        thrower.fire = [] { throw std::runtime_error("listener failed"); };
        QObject::connect(pm.undoStack(), SIGNAL(canUndoChanged(bool)), &thrower, SLOT(run()));

        int stressId = -1;
        bool escaped = false;
        try {
            stressId = pm.addStress(Model::Stress());
        } catch (...) {
            escaped = true;
        }
        QObject::disconnect(pm.undoStack(), SIGNAL(canUndoChanged(bool)), &thrower, SLOT(run()));
        QVERIFY2(!escaped, "an undo-stack listener's exception escaped a history-clearing edit");
        QVERIFY(stressId >= 0);
        QVERIFY(pm.isDirty());
        QCOMPARE(pm.undoStack()->count(), 0);
    }

    // Hard data follows the same seam rule as materials, BCs and stresses: an invalid point is refused.
    void addHardDataPoint_rejectsInvalidPoint() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint bad;
        bad.x = std::nan("");
        QCOMPARE(pm.addHardDataPoint(bad), -1);
        QVERIFY(!pm.hardData().getDataPoint(0));
        QVERIFY(!pm.isDirty());
    }

    void updateHardDataPoint_rejectsInvalidPointAndKeepsStored() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint good;
        good.x = 1.0;
        good.y = 2.0;
        good.z = 3.0;
        const int id = pm.addHardDataPoint(good);
        QVERIFY(id >= 0);
        Model::HardDataPoint bad = good;
        bad.x = std::nan("");
        QVERIFY(!pm.updateHardDataPoint(id, bad));
        QVERIFY(!pm.updateHardDataPoint(99, good)); // index past the end
        QVERIFY(!pm.updateHardDataPoint(-1, good)); // negative index
        QCOMPARE(pm.hardData().getDataPoint(id)->x, 1.0);
        QVERIFY(pm.updateHardDataPoint(id, good));
    }

    // New input through the seam gets the table range check (entryMessage), not just isValid().
    void hardDataEditsRejectValuesOutsideTheTableRange() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::HardDataPoint outOfRange;
        outOfRange.hydraulicConductivityX =
            Model::hydroPropertyRange(Model::HydroProperty::Kx).maxValue * 10.0;
        QVERIFY(outOfRange.isValid()); // still loadable from a saved project
        QCOMPARE(pm.addHardDataPoint(outOfRange), -1);
        const int id = pm.addHardDataPoint(Model::HardDataPoint{});
        QVERIFY(id >= 0);
        QVERIFY(!pm.updateHardDataPoint(id, outOfRange));
        QVERIFY(!pm.hardData().getDataPoint(id)->hydraulicConductivityX);
    }

};

QTEST_GUILESS_MAIN(TstProjectEdits)
#include "tst_project_edits.moc"

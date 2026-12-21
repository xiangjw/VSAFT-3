#include <QtTest/QtTest>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include "GridPanel.h"
#include "GridDialog.h"
#include "ProjectFile.h"
#include "ProjectManager.h"

class TstGridPanel : public QObject {
  Q_OBJECT

  static QPushButton* button(GridPanel& panel, const QString& text) {
    for (auto* candidate : panel.findChildren<QPushButton*>()) {
      if (candidate->text() == text) return candidate;
    }
    return nullptr;
  }

  static QTableWidget* openXEditor(GridPanel& panel) {
    auto* edit = button(panel, "Edit X");
    if (!edit) return nullptr;
    auto* section = qobject_cast<QGroupBox*>(edit->parentWidget());
    if (!section) return nullptr;
    section->setChecked(true);
    edit->click();
    return panel.findChild<QTableWidget*>();
  }

  static QString applyAndReadMessage(QPushButton& apply) {
    QString message;
    QTimer closeMessage;
    closeMessage.setSingleShot(true);
    QObject::connect(&closeMessage, &QTimer::timeout, &apply, [&message] {
      if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
        message = dialog->text();
        dialog->accept();
      }
    });
    closeMessage.start(0);
    apply.click();
    return message;
  }

private slots:
  void gridCreationControlsHaveConsistentLimits() {
    GridPanel panel;
    GridDialog dialog;
    auto* tabs = dialog.findChild<QTabWidget*>();
    QVERIFY(tabs);
    const auto panelCounts = panel.findChildren<QSpinBox*>();
    const auto uniformCounts = tabs->widget(0)->findChildren<QSpinBox*>();
    const auto panelSizes = panel.findChildren<QDoubleSpinBox*>();
    const auto dialogSizes = tabs->widget(0)->findChildren<QDoubleSpinBox*>();
    QCOMPARE(panelCounts.size(), 3);
    QCOMPARE(uniformCounts.size(), 3);
    QCOMPARE(panelSizes.size(), 3);
    QCOMPARE(dialogSizes.size(), 3);

    for (int axis = 0; axis < 3; ++axis) {
      for (auto* count : {panelCounts[axis], uniformCounts[axis]}) {
        QCOMPARE(count->minimum(), 1);
        QCOMPARE(count->maximum(), axis == 2 ? 200 : 500);
        count->setValue(0);
        QCOMPARE(count->value(), 1);
        count->setValue(42);
        QCOMPARE(count->value(), 42);
        count->setValue(501);
        QCOMPARE(count->value(), axis == 2 ? 200 : 500);
      }
    }
    for (int axis = 0; axis < 3; ++axis) {
      for (auto* size : {panelSizes[axis], dialogSizes[axis]}) {
        QCOMPARE(size->minimum(), 0.001);
        QCOMPARE(size->maximum(), 1000000.0);
        QCOMPARE(size->decimals(), 3);
        size->setValue(0.0);
        QCOMPARE(size->value(), 0.001);
        size->setValue(12.345);
        QCOMPARE(size->value(), 12.345);
        size->setValue(1000001.0);
        QCOMPARE(size->value(), 1000000.0);
      }
    }
  }

  // Only uniform grids can be created from the dialog; other tabs must not offer a choice that does nothing.
  void gridDialogOffersOnlyUniformGrid() {
    GridDialog dialog;
    auto* tabs = dialog.findChild<QTabWidget*>();
    QVERIFY(tabs);
    QCOMPARE(tabs->count(), 1);
    QCOMPARE(tabs->tabText(0), QString("Uniform Grid"));
  }

  void createsGridWithMinimumSpacing() {
    GridPanel panel;
    const auto spacings = panel.findChildren<QDoubleSpinBox*>();
    QCOMPARE(spacings.size(), 3);
    for (auto* spacing : spacings) {
      QCOMPARE(spacing->minimum(), 0.001);
      spacing->setValue(0.001);
    }
    QSignalSpy created(&panel, &GridPanel::signalCreateGrid);
    for (auto* button : panel.findChildren<QPushButton*>()) {
      if (button->text() == "Create Grid") button->click();
    }
    QCOMPARE(created.count(), 1);
    const auto values = created.takeFirst();
    QCOMPARE(values[3].toDouble(), 0.001);
    QCOMPARE(values[4].toDouble(), 0.001);
    QCOMPARE(values[5].toDouble(), 0.001);
  }

  void rejectsGridEditsWithSpecificFeedback_data() {
    QTest::addColumn<int>("nx");
    QTest::addColumn<int>("ny");
    QTest::addColumn<QString>("size");
    QTest::addColumn<QString>("subdivisions");
    QTest::addColumn<QString>("expectedMessage");
    QTest::newRow("point limit") << 1 << 50000 << QString("1") << QString("10") << QString("size limit");
    QTest::newRow("coordinate precision") << 2 << 1 << QString("1e16") << QString("1")
                                          << QString("distinct coordinates");
  }

  void rejectsGridEditsWithSpecificFeedback() {
    QFETCH(int, nx);
    QFETCH(int, ny);
    QFETCH(QString, size);
    QFETCH(QString, subdivisions);
    QFETCH(QString, expectedMessage);
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(nx, ny, 1, 1.0, 1.0, 1.0));
    pm.markClean();
    GridPanel panel;
    auto* apply = button(panel, "Apply");
    auto* table = openXEditor(panel);
    QVERIFY(apply && table);
    QCOMPARE(table->rowCount(), nx);
    table->item(0, 1)->setText(size);
    table->item(0, 2)->setText(subdivisions);

    QSignalSpy applied(&panel, &GridPanel::signalAxisEditApplied);
    const auto message = applyAndReadMessage(*apply);
    QVERIFY2(message.contains(expectedMessage), qPrintable(message));
    QCOMPARE(applied.count(), 0);
    QCOMPARE(table->item(0, 1)->text(), size);
    QCOMPARE(table->item(0, 2)->text(), subdivisions);
    QCOMPARE(pm.gridData().refinedNx(), nx);
    QCOMPARE(pm.undoStack()->count(), 0);
    QVERIFY(!pm.isDirty());
  }

  // The spacing dialog accepts up to 1e6; the panel must accept the same range, or a value the dialog allows cannot be entered here.
  void spacingAcceptsTheSameUpperLimitAsTheDialog() {
    GridPanel panel;
    const auto spacings = panel.findChildren<QDoubleSpinBox*>();
    QCOMPARE(spacings.size(), 3);
    for (auto* spacing : spacings) {
      spacing->setValue(5000.0);
      QCOMPARE(spacing->value(), 5000.0);
    }
  }

  void appliesSpacingBesideAnUnchangedLegacySubdivision() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    constexpr int legacyLevel = Module::ProjectManager::kMaxRefinementLevel + 1;
    pm.gridData().refineCellsInDirection('X', 0, 0, legacyLevel);
    QVERIFY(pm.rebuildGrid());
    pm.gridData().resizeCellProperties(legacyLevel + 1);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath("legacy.vsp");
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    pm.newProject();
    QVERIFY(Module::loadProjectFile(path).ok());

    GridPanel panel;
    auto* apply = button(panel, "Apply");
    auto* table = openXEditor(panel);
    QVERIFY(apply && table);
    QCOMPARE(table->rowCount(), 2);
    QCOMPARE(table->item(0, 2)->text(), QString::number(legacyLevel));
    table->item(0, 1)->setText("2");
    QSignalSpy applied(&panel, &GridPanel::signalAxisEditApplied);
    const auto message = applyAndReadMessage(*apply);
    QVERIFY2(message.contains("X-direction spacing updated"), qPrintable(message));
    QCOMPARE(applied.count(), 1);
    QCOMPARE(pm.gridData().xSpacing()[0], 2.0);
    QCOMPARE(int(pm.gridData().xRefinement()[0]), legacyLevel);
    QCOMPARE(pm.undoStack()->count(), 1);
    QVERIFY(pm.undoStack()->undo());
    QCOMPARE(pm.gridData().xSpacing()[0], 1.0);
    QCOMPARE(int(pm.gridData().xRefinement()[0]), legacyLevel);

    panel.updateGridInfo();
    const auto unchanged = applyAndReadMessage(*apply);
    QVERIFY2(unchanged.contains("No spacing or refinement changes"), qPrintable(unchanged));
    QCOMPARE(applied.count(), 1);
    QVERIFY(pm.undoStack()->canRedo());
    QVERIFY(!pm.isDirty());
  }
};

QTEST_MAIN(TstGridPanel)
#include "tst_grid_panel.moc"

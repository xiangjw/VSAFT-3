#include <QtTest/QtTest>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QTextBrowser>
#include "SimulationRunner.h"

// Phase 2.4: the Run Simulation dialog driven by a fake solver.
// The real SLE3D.dll path is covered by the manual smoke test (section 4).
class FakeSolver : public SolverRunner {
public:
  std::function<bool(const Callbacks&, FakeSolver&)> script;
  QString workingDir;
  QAtomicInt cancelled{0};

  bool run(const QString& dir, const Callbacks& callbacks) override {
    workingDir = dir;
    return script(callbacks, *this);
  }
  void cancel() override { cancelled.storeRelaxed(1); }
};

class TstSimulationRunner : public QObject {
  Q_OBJECT

  static QString output(SimulationRunner& dialog) {
    return dialog.findChild<QTextBrowser*>()->toPlainText();
  }
  static QPushButton* button(SimulationRunner& dialog, QDialogButtonBox::StandardButton which) {
    return dialog.findChild<QDialogButtonBox*>()->button(which);
  }

private slots:
  void showsProgressAndReportsSuccess() {
    auto solver = std::make_unique<FakeSolver>();
    FakeSolver* fake = solver.get();
    fake->script = [](const SolverRunner::Callbacks& cb, FakeSolver&) {
      cb.onProgress("3 -D model");
      cb.onProgress("Start checking input files.");
      return true;
    };

    SimulationRunner dialog("C:/runs/case1", std::move(solver));
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);

    QTRY_COMPARE(completed.count(), 1);
    QCOMPARE(completed.at(0).at(0).toBool(), true);
    QVERIFY(dialog.wasSuccessful());
    QCOMPARE(fake->workingDir, QString("C:/runs/case1"));
    const QString text = output(dialog);
    QVERIFY(text.contains("3 -D model\nStart checking input files."));
    QVERIFY(text.contains("Simulation completed successfully!"));
    QVERIFY(!button(dialog, QDialogButtonBox::Abort)->isEnabled());
    QVERIFY(button(dialog, QDialogButtonBox::Close)->isEnabled());
  }

  void showsSolverErrorAndReportsFailure() {
    auto solver = std::make_unique<FakeSolver>();
    solver->script = [](const SolverRunner::Callbacks& cb, FakeSolver&) {
      cb.onError("Failed to load DLL: not a valid Win32 application");
      return false;
    };

    SimulationRunner dialog("C:/runs/case1", std::move(solver));
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);

    QTRY_COMPARE(completed.count(), 1);
    QCOMPARE(completed.at(0).at(0).toBool(), false);
    QVERIFY(!dialog.wasSuccessful());
    const QString text = output(dialog);
    QVERIFY(text.contains("Error: Failed to load DLL: not a valid Win32 application"));
    QVERIFY(!text.contains("Simulation completed successfully!"));
    QVERIFY(!button(dialog, QDialogButtonBox::Abort)->isEnabled());
    QVERIFY(button(dialog, QDialogButtonBox::Close)->isEnabled());
  }

  void abortCancelsRunningSolver() {
    auto solver = std::make_unique<FakeSolver>();
    FakeSolver* fake = solver.get();
    fake->script = [](const SolverRunner::Callbacks& cb, FakeSolver& self) {
      cb.onProgress("iteration 1");
      QDeadlineTimer deadline(10000);
      while (self.cancelled.loadRelaxed() == 0 && !deadline.hasExpired()) {
        QThread::msleep(5);
      }
      return false;
    };

    SimulationRunner dialog("C:/runs/case1", std::move(solver));
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
    QTRY_VERIFY(output(dialog).contains("iteration 1"));

    button(dialog, QDialogButtonBox::Abort)->click();

    QCOMPARE(fake->cancelled.loadRelaxed(), 1);
    QTRY_COMPARE(completed.count(), 1);
    QCOMPARE(completed.at(0).at(0).toBool(), false);
    QVERIFY(output(dialog).contains("Abort requested..."));
    QVERIFY(!button(dialog, QDialogButtonBox::Abort)->isEnabled());
    QVERIFY(button(dialog, QDialogButtonBox::Close)->isEnabled());
  }
};

QTEST_MAIN(TstSimulationRunner)
#include "tst_simulation_runner.moc"

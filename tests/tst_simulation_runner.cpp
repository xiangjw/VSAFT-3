#include <QtTest/QtTest>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTextBrowser>
#include "SimulationRunner.h"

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
  void reportsMissingDllAsFailure() {
    const QByteArray workDirVariable = "VSAFT_MISSING_DLL_TEST_WORK_DIR";
    const QString workingDir = qEnvironmentVariable(workDirVariable.constData());
    if (workingDir.isEmpty()) {
      // A fresh executable directory isolates discovery from the staged solver.
      QTemporaryDir executableDir;
      QTemporaryDir simulationDir;
      QVERIFY(executableDir.isValid());
      QVERIFY(simulationDir.isValid());

      const QString source = QCoreApplication::applicationFilePath();
      const QString executable = executableDir.filePath(QFileInfo(source).fileName());
      QVERIFY(QFile::copy(source, executable));

      auto environment = QProcessEnvironment::systemEnvironment();
      const QString separator(QDir::listSeparator());
      environment.insert("PATH", QCoreApplication::applicationDirPath() +
                                  separator + environment.value("PATH"));
      environment.insert("QT_PLUGIN_PATH", QCoreApplication::libraryPaths().join(separator));
      environment.insert(QString::fromLatin1(workDirVariable), simulationDir.path());
      QProcess child;
      child.setProcessEnvironment(environment);
      child.setProcessChannelMode(QProcess::MergedChannels);
      child.start(executable, {"reportsMissingDllAsFailure"});
      QVERIFY2(child.waitForStarted(), qPrintable(child.errorString()));
      QVERIFY2(child.waitForFinished(), qPrintable(child.errorString()));
      const QByteArray result = child.readAll();
      QVERIFY2(child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0,
               result.constData());
      return;
    }

    SimulationRunner dialog(workingDir);
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
    QTRY_VERIFY(button(dialog, QDialogButtonBox::Close)->isEnabled());

    const QString text = output(dialog);
    QVERIFY(text.contains("SLE3D.dll not found"));
    QVERIFY(text.contains(QCoreApplication::applicationDirPath() + "/SLE3D.dll"));
    QVERIFY(text.contains(workingDir + "/SLE3D.dll"));
    QVERIFY(!button(dialog, QDialogButtonBox::Abort)->isEnabled());
    QCOMPARE(completed.count(), 1);
    QCOMPARE(completed.at(0).at(0).toBool(), false);
  }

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

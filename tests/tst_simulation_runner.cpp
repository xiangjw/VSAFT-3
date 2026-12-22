#include <QtTest/QtTest>
#include <QApplication>
#include <QDialogButtonBox>
#include <QIcon>
#include <QPixmap>
#include <QWidget>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QLockFile>
#include <QSemaphore>
#include <QTimer>
#include <cstdio>
#include <cstring>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTextBrowser>
#include "SimulationRunner.h"

class FakeSolver : public SolverExecution {
public:
  std::function<bool(const Callbacks&, FakeSolver&)> script;
  QString workingDir;
  QAtomicInt cancelled{0};

  Result run(const QString& dir, const Callbacks& callbacks) override {
    workingDir = dir;
    return {script(callbacks, *this)
                ? SolverExecution::Outcome::Completed
                : SolverExecution::Outcome::Failed,
            {}};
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
  static QIcon makeIcon(const Qt::GlobalColor color) {
    QPixmap pixmap(16, 16);
    pixmap.fill(color);
    return QIcon(pixmap);
  }

private slots:
  void usesApplicationIconNotParentIcon() {
    const QIcon appIcon(makeIcon(Qt::green));
    const QIcon parentIcon(makeIcon(Qt::red));
    const QIcon previousAppIcon = QApplication::windowIcon();
    QApplication::setWindowIcon(appIcon);

    QWidget parent;
    parent.setWindowIcon(parentIcon);
    SimulationRunner dialog(".", &parent);

    QCOMPARE(dialog.windowIcon().cacheKey(), appIcon.cacheKey());
    QVERIFY(dialog.windowIcon().cacheKey() != parentIcon.cacheKey());
    QApplication::setWindowIcon(previousAppIcon);
  }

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

  void inProcessAdapterReportsDllLoadFailure() {
    QTemporaryDir workingDir;
    QVERIFY(workingDir.isValid());

    Sle3dDllExecution solver(workingDir.filePath("missing.dll"));
    QStringList errors;
    const auto result = solver.run(
        workingDir.path(),
        {[](const QString&) {},
         [&](const QString& message) { errors.append(message); }});

    QVERIFY(result.outcome == SolverExecution::Outcome::Failed);
    QVERIFY(!errors.isEmpty());
    QVERIFY(errors.first().contains("Failed to load DLL"));
  }

  void workerEntrypointReportsDllFailure() {
    QTemporaryDir workingDir;
    QVERIFY(workingDir.isValid());

    QCOMPARE(runSolverWorker(workingDir.filePath("missing.dll"), QString()), 1);
  }

  void showsProgressAndReportsSuccess() {
    auto solver = std::make_unique<FakeSolver>();
    FakeSolver* fake = solver.get();
    fake->script = [](const SolverExecution::Callbacks& cb, FakeSolver&) {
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

  void abortAfterExecutionCompletesKeepsSuccess() {
    SimulationRunner* dialogPointer = nullptr;
    auto solver = std::make_unique<FakeSolver>();
    solver->script = [&](const SolverExecution::Callbacks&, FakeSolver&) {
      QMetaObject::invokeMethod(
          dialogPointer,
          [dialogPointer] {
            button(*dialogPointer, QDialogButtonBox::Abort)->click();
          },
          Qt::QueuedConnection);
      return true;
    };

    SimulationRunner dialog(".", std::move(solver));
    dialogPointer = &dialog;
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);

    QTRY_COMPARE(completed.count(), 1);
    QVERIFY(dialog.wasSuccessful());
  }

  void showsSolverErrorAndReportsFailure() {
    auto solver = std::make_unique<FakeSolver>();
    solver->script = [](const SolverExecution::Callbacks& cb, FakeSolver&) {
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

  void abortKeepsDialogResponsiveUntilSolverReturns() {
    QSemaphore release;
    auto solver = std::make_unique<FakeSolver>();
    solver->script = [&](const SolverExecution::Callbacks& cb, FakeSolver&) {
      cb.onProgress("ready");
      release.tryAcquire(1, 2500);
      return false;
    };
    SimulationRunner dialog(".", std::move(solver));
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
    dialog.open();
    QTRY_VERIFY(output(dialog).contains("ready"));
    button(dialog, QDialogButtonBox::Abort)->click();
    bool pending = false;
    QTimer::singleShot(0, &dialog, [&] {
      pending = dialog.isVisible() && completed.isEmpty()
          && !button(dialog, QDialogButtonBox::Close)->isEnabled()
          && !button(dialog, QDialogButtonBox::Abort)->isEnabled();
      release.release();
    });
    QTRY_COMPARE(completed.count(), 1);
    QVERIFY(pending);
    QCOMPARE(completed.first().first().toBool(), false);
    QVERIFY(button(dialog, QDialogButtonBox::Close)->isEnabled());
  }

  void workerCompletion_data() {
    QTest::addColumn<bool>("solverReturned");
    QTest::newRow("zero exit before solver returns") << false;
    QTest::newRow("confirmed solver return") << true;
  }

  void workerCompletion() {
    QFETCH(bool, solverReturned);
    QTemporaryDir runDir;
    QVERIFY(runDir.isValid());
    QFile dll(runDir.filePath("SLE3D.dll"));
    QVERIFY(dll.open(QIODevice::WriteOnly));
    dll.close();
    QFile scenario(runDir.filePath(solverReturned ? "successful-run" : "early-stop"));
    QVERIFY(scenario.open(QIODevice::WriteOnly));
    scenario.close();
    SimulationRunner dialog(runDir.path());
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
    QTRY_COMPARE(completed.count(), 1);
    if (!solverReturned) {
      QVERIFY(output(dialog).contains("singular test matrix"));
      QVERIFY(output(dialog).contains("before confirming Simulation completion"));
    }
    QCOMPARE(completed.first().first().toBool(), solverReturned);
    QCOMPARE(dialog.wasSuccessful(), solverReturned);
  }

  void abortStopsUnresponsiveSolverBeforeCompletion() {
    QTemporaryDir runDir;
    QVERIFY(runDir.isValid());
    QFile dll(runDir.filePath("SLE3D.dll"));
    QVERIFY(dll.open(QIODevice::WriteOnly));
    dll.close();
    QLockFile resource(runDir.filePath("simulation.lock"));
    SimulationRunner dialog(runDir.path());
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
    bool stoppedAtCompletion = false;
    connect(&dialog, &SimulationRunner::simulationCompleted, &dialog, [&] {
      stoppedAtCompletion = resource.tryLock();
    });
    dialog.open();
    QTRY_VERIFY(output(dialog).contains("solver busy"));
    QVERIFY(!resource.tryLock());
    button(dialog, QDialogButtonBox::Abort)->click();
    QVERIFY(completed.isEmpty());
    QVERIFY(!button(dialog, QDialogButtonBox::Close)->isEnabled());
    QVERIFY(completed.wait(8000));
    QVERIFY(stoppedAtCompletion);
    QVERIFY(button(dialog, QDialogButtonBox::Close)->isEnabled());
    QCoreApplication::processEvents();
    QCOMPARE(completed.size(), 1);
    QCOMPARE(completed.first().first().toBool(), false);
  }

  void abortCancelsRunningSolver() {
    auto solver = std::make_unique<FakeSolver>();
    FakeSolver* fake = solver.get();
    fake->script = [](const SolverExecution::Callbacks& cb, FakeSolver& self) {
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

int main(int argc, char** argv) {
  if (argc == 4 && std::strcmp(argv[1], "--simulation-worker") == 0) {
    QCoreApplication app(argc, argv);
    if (QFile::exists("successful-run")) {
      QFile confirmation(app.arguments().at(3));
      return confirmation.open(QIODevice::WriteOnly | QIODevice::NewOnly) ? 0 : 1;
    }
    if (QFile::exists("early-stop")) {
      std::puts("singular test matrix");
      return 0;
    }
    QLockFile resource("simulation.lock");
    if (!resource.tryLock()) return 1;
    std::puts("solver busy");
    std::fflush(stdout);
    QThread::sleep(12); // Independent watchdog for an ignored shutdown request.
    return 0;
  }
  QApplication app(argc, argv);
  TstSimulationRunner tests;
  return QTest::qExec(&tests, argc, argv);
}
#include "tst_simulation_runner.moc"

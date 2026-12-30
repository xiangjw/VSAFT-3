#include <QtTest/QtTest>
#include <QApplication>
#include <QDialogButtonBox>
#include <QIcon>
#include <QLabel>
#include <QProgressBar>
#include <QPixmap>
#include <QWidget>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QLockFile>
#include <QScopeGuard>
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
  SolverBackend backend{SolverBackend::Legacy};
  QAtomicInt cancelled{0};

  Result run(const QString& dir, SolverBackend requested, const Callbacks& callbacks) override {
    backend = requested;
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
  static constexpr std::pair<SolverBackend, const char*> BackendEchoes[] = {
      {SolverBackend::Mkl, "backend=mkl"}, {SolverBackend::Legacy, "backend=legacy"}};

  // A run directory whose stand-in worker prints the backend it was given.
  static void makeEchoBackendRun(const QTemporaryDir& runDir) {
    for (const auto& name : {"SLE3D.dll", "echo-backend"}) {
      QFile file(runDir.filePath(name));
      QVERIFY(file.open(QIODevice::WriteOnly));
    }
  }

  // Puts SLE_SOLVER back to its value at the call when the guard leaves scope.
  static auto restoreSolverVariableOnExit() {
    return qScopeGuard([original = qgetenv("SLE_SOLVER"), wasSet = qEnvironmentVariableIsSet("SLE_SOLVER")] {
      if (wasSet) qputenv("SLE_SOLVER", original);
      else qunsetenv("SLE_SOLVER");
    });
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
    SimulationRunner dialog(".", SolverBackend::Legacy, &parent);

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

    SimulationRunner dialog(workingDir, SolverBackend::Legacy);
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
        workingDir.path(), SolverBackend::Legacy,
        {[](const QString&) {},
         [&](const QString& message) { errors.append(message); }});

    QVERIFY(result.outcome == SolverExecution::Outcome::Failed);
    QVERIFY(!errors.isEmpty());
    QVERIFY(errors.first().contains("Failed to load DLL"));
  }

  void workerEntrypointReportsDllFailure() {
    QTemporaryDir workingDir;
    QVERIFY(workingDir.isValid());

    QCOMPARE(runSolverWorker({workingDir.filePath("missing.dll"), QString(), SolverBackend::Legacy}), 1);
  }

  void showsProgressAndReportsSuccess() {
    auto solver = std::make_unique<FakeSolver>();
    FakeSolver* fake = solver.get();
    fake->script = [](const SolverExecution::Callbacks& cb, FakeSolver&) {
      cb.onProgress("3 -D model");
      cb.onProgress("Start checking input files.");
      return true;
    };

    SimulationRunner dialog("C:/runs/case1", SolverBackend::Legacy, std::move(solver));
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

    SimulationRunner dialog(".", SolverBackend::Legacy, std::move(solver));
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

    SimulationRunner dialog("C:/runs/case1", SolverBackend::Legacy, std::move(solver));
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
    SimulationRunner dialog(".", SolverBackend::Legacy, std::move(solver));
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
    SimulationRunner dialog(runDir.path(), SolverBackend::Legacy);
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
    QTRY_COMPARE(completed.count(), 1);
    if (!solverReturned) {
      QVERIFY(output(dialog).contains("singular test matrix"));
      QVERIFY(output(dialog).contains("before confirming Simulation completion"));
    }
    QCOMPARE(completed.first().first().toBool(), solverReturned);
    QCOMPARE(dialog.wasSuccessful(), solverReturned);
  }

  void inputCheckResult_data() {
    QTest::addColumn<QString>("scenario");
    QTest::addColumn<bool>("succeeds");
    QTest::newRow("solver input check fails") << "input-error" << false;
    QTest::newRow("stale error file from an earlier run") << "successful-run" << true;
  }

  // The solver returns normally after its input check fails and leaves
  // O-error message.dat behind; that run is a failure, not a success.
  void inputCheckResult() {
    QFETCH(QString, scenario);
    QFETCH(bool, succeeds);
    QTemporaryDir runDir;
    QVERIFY(runDir.isValid());
    for (const auto& name : {QStringLiteral("SLE3D.dll"), scenario, QStringLiteral("O-error message.dat")}) {
      QFile file(runDir.filePath(name));
      QVERIFY(file.open(QIODevice::WriteOnly));
    }
    SimulationRunner dialog(runDir.path(), SolverBackend::Legacy);
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
    QTRY_COMPARE(completed.count(), 1);
    QCOMPARE(completed.first().first().toBool(), succeeds);
    const QString text = output(dialog);
    QCOMPARE(text.contains("Simulation completed successfully!"), succeeds);
    if (!succeeds) {
      QVERIFY(text.contains(QDir::toNativeSeparators(runDir.filePath("O-error message.dat"))));
    }
    QAbstractButton* openErrors = nullptr;
    for (auto* candidate : dialog.findChild<QDialogButtonBox*>()->buttons())
      if (candidate->text() == "Open Error File") openErrors = candidate;
    QVERIFY(openErrors);
    QCOMPARE(openErrors->isVisibleTo(&dialog), !succeeds);
  }

  void showsRunningStateAndElapsedTime() {
    QSemaphore release;
    auto solver = std::make_unique<FakeSolver>();
    solver->script = [&](const SolverExecution::Callbacks&, FakeSolver&) {
      release.tryAcquire(1, 5000);
      return true;
    };
    SimulationRunner dialog(".", SolverBackend::Legacy, std::move(solver));
    QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
    QCOMPARE(dialog.windowTitle(), QString("Run Simulation"));
    auto* bar = dialog.findChild<QProgressBar*>();
    auto* elapsed = dialog.findChild<QLabel*>("elapsedLabel");
    QVERIFY(bar);
    QVERIFY(elapsed);
    QTRY_VERIFY(elapsed->text().startsWith("Running"));
    QCOMPARE(bar->maximum(), 0);  // busy indicator while the solver runs
    release.release();
    QTRY_COMPARE(completed.count(), 1);
    QVERIFY(elapsed->text().startsWith("Finished in"));
    QCOMPARE(bar->maximum(), 1);
  }

  void backendReachesSolverOnEachRun() {
    for (const auto backend : {SolverBackend::Mkl, SolverBackend::Legacy, SolverBackend::Mkl}) {
      auto solver = std::make_unique<FakeSolver>();
      FakeSolver* fake = solver.get();
      fake->script = [](const SolverExecution::Callbacks&, FakeSolver&) { return true; };
      SimulationRunner dialog(".", backend, std::move(solver));
      QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
      QTRY_COMPARE(completed.count(), 1);
      QVERIFY(fake->backend == backend);
    }
  }

  void processAdapterPassesBackendToWorker() {
    QTemporaryDir runDir;
    QVERIFY(runDir.isValid());
    makeEchoBackendRun(runDir);
    for (const auto& [backend, text] : BackendEchoes) {
      SimulationRunner dialog(runDir.path(), backend);
      QSignalSpy completed(&dialog, &SimulationRunner::simulationCompleted);
      QTRY_COMPARE(completed.count(), 1);
      QVERIFY(output(dialog).contains(text));
    }
  }

  void backendNamesRoundTripAndRejectUnknown() {
    QVERIFY(parseSolverBackend(solverBackendName(SolverBackend::Mkl)) == SolverBackend::Mkl);
    QVERIFY(parseSolverBackend(solverBackendName(SolverBackend::Legacy)) == SolverBackend::Legacy);
    QVERIFY(!parseSolverBackend("MKL").has_value());
    QVERIFY(!parseSolverBackend("").has_value());
  }

  void workerArgumentsRequireDllConfirmationAndBackend() {
    const auto parsed = parseWorkerArguments({"vsaft", "--simulation-worker", "a.dll", "done.txt", "mkl"});
    QVERIFY(parsed.has_value());
    QCOMPARE(parsed->dllPath, QString("a.dll"));
    QCOMPARE(parsed->confirmationPath, QString("done.txt"));
    QVERIFY(parsed->backend == SolverBackend::Mkl);

    // The pre-backend three-argument form and an unknown backend are both rejected.
    QVERIFY(!parseWorkerArguments({"vsaft", "--simulation-worker", "a.dll", "done.txt"}).has_value());
    QVERIFY(!parseWorkerArguments({"vsaft", "--simulation-worker", "a.dll", "done.txt", "fast"}).has_value());
    QVERIFY(!parseWorkerArguments({"vsaft", "--simulation-worker", "a.dll", "done.txt", "mkl", "x"}).has_value());
  }

  void scopedEnvironmentSetsAndRestoresSolverVariable() {
    const auto restore = restoreSolverVariableOnExit();

    qunsetenv("SLE_SOLVER");
    {
      ScopedSolverEnvironment scope(SolverBackend::Mkl);
      QCOMPARE(qgetenv("SLE_SOLVER"), QByteArray("mkl"));
    }
    QVERIFY(!qEnvironmentVariableIsSet("SLE_SOLVER"));

    qputenv("SLE_SOLVER", "previous");
    {
      ScopedSolverEnvironment scope(SolverBackend::Legacy);
      QVERIFY(!qEnvironmentVariableIsSet("SLE_SOLVER"));
    }
    QCOMPARE(qgetenv("SLE_SOLVER"), QByteArray("previous"));
  }

  void inProcessAdapterSetsSolverVariableOnlyDuringRun() {
    const auto restore = restoreSolverVariableOnExit();
    qputenv("SLE_SOLVER", "user");
    QTemporaryDir runDir;
    QVERIFY(runDir.isValid());
    Sle3dDllExecution adapter(QStringLiteral(FAKE_SLE3D_PATH));
    for (const auto& [backend, seen] : {std::pair{SolverBackend::Mkl, "SLE_SOLVER=mkl"},
                                        std::pair{SolverBackend::Legacy, "SLE_SOLVER=<unset>"}}) {
      QStringList lines;
      const auto result = adapter.run(
          runDir.path(), backend,
          {[&](const QString& message) { lines.append(message); }, [](const QString&) {}});
      QVERIFY(result.outcome == SolverExecution::Outcome::Completed);
      QCOMPARE(lines, QStringList{seen});
      QCOMPARE(qgetenv("SLE_SOLVER"), QByteArray("user"));
    }
  }

  void oneProcessAdapterServesTwoBackends() {
    QTemporaryDir runDir;
    QVERIFY(runDir.isValid());
    makeEchoBackendRun(runDir);
    ProcessSolverExecution adapter;
    for (const auto& [backend, text] : BackendEchoes) {
      QStringList lines;
      const auto result = adapter.run(
          runDir.path(), backend,
          {[&](const QString& message) { lines.append(message); }, [](const QString&) {}});
      QVERIFY(result.outcome == SolverExecution::Outcome::Completed);
      QVERIFY(lines.contains(text));
    }
  }

  void abortStopsUnresponsiveSolverBeforeCompletion() {
    QTemporaryDir runDir;
    QVERIFY(runDir.isValid());
    QFile dll(runDir.filePath("SLE3D.dll"));
    QVERIFY(dll.open(QIODevice::WriteOnly));
    dll.close();
    QLockFile resource(runDir.filePath("simulation.lock"));
    SimulationRunner dialog(runDir.path(), SolverBackend::Legacy);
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

    SimulationRunner dialog("C:/runs/case1", SolverBackend::Legacy, std::move(solver));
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
  if (argc == 5 && std::strcmp(argv[1], "--simulation-worker") == 0) {
    QCoreApplication app(argc, argv);
    if (QFile::exists("echo-backend")) {
      std::printf("backend=%s\n", argv[4]);
      std::fflush(stdout);
      QFile confirmation(app.arguments().at(3));
      return confirmation.open(QIODevice::WriteOnly | QIODevice::NewOnly) ? 0 : 1;
    }
    if (QFile::exists("input-error")) {
      // As SLE3D's check_input: the error file stays, slemain returns normally.
      QFile errors("O-error message.dat");
      if (!errors.open(QIODevice::WriteOnly) || errors.write("check 1 failed\n") < 0) return 1;
      std::puts("Error in input files. Please check \"error message.dat\" for more information.");
      QFile confirmation(app.arguments().at(3));
      return confirmation.open(QIODevice::WriteOnly | QIODevice::NewOnly) ? 0 : 1;
    }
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

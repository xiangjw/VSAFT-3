#include "SolverExecution.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLibrary>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>

#include <cstdio>

namespace {

const SolverExecution::Callbacks* activeCallbacks = nullptr;
const QAtomicInt* activeCancelled = nullptr;

void onSolverMessage(const char* msg) {
  if (activeCallbacks && activeCancelled->loadRelaxed() == 0) {
    activeCallbacks->onProgress(QString::fromLocal8Bit(msg));
  }
}

SolverExecution::Result failed(const SolverExecution::Callbacks& callbacks,
                               const QString& message) {
  callbacks.onError(message);
  return {SolverExecution::Outcome::Failed, message};
}

void reportLines(QProcess& process, QByteArray& pending,
                 const SolverExecution::Callbacks& callbacks, bool final) {
  pending += process.readAll();
  while (true) {
    const qsizetype newline = pending.indexOf('\n');
    if (newline < 0) break;
    callbacks.onProgress(QString::fromUtf8(pending.left(newline)).trimmed());
    pending.remove(0, newline + 1);
  }
  if (final && !pending.isEmpty()) {
    callbacks.onProgress(QString::fromUtf8(pending).trimmed());
    pending.clear();
  }
}

QStringList solverDllCandidates(const QString& workingDir) {
  return {
      QCoreApplication::applicationDirPath() + "/SLE3D.dll",
      workingDir + "/SLE3D.dll",
  };
}

} // namespace

ScopedSolverEnvironment::ScopedSolverEnvironment(SolverBackend backend)
    : previous_(qgetenv("SLE_SOLVER")), wasSet_(qEnvironmentVariableIsSet("SLE_SOLVER")) {
  if (backend == SolverBackend::Mkl)
    qputenv("SLE_SOLVER", solverBackendName(backend).toLatin1());
  else
    qunsetenv("SLE_SOLVER");
}

ScopedSolverEnvironment::~ScopedSolverEnvironment() {
  if (wasSet_)
    qputenv("SLE_SOLVER", previous_);
  else
    qunsetenv("SLE_SOLVER");
}

QString solverBackendName(SolverBackend backend) {
  return backend == SolverBackend::Mkl ? QStringLiteral("mkl") : QStringLiteral("legacy");
}

std::optional<SolverBackend> parseSolverBackend(const QString& name) {
  if (name == solverBackendName(SolverBackend::Mkl)) return SolverBackend::Mkl;
  if (name == solverBackendName(SolverBackend::Legacy)) return SolverBackend::Legacy;
  return std::nullopt;
}

std::optional<WorkerArguments> parseWorkerArguments(const QStringList& arguments) {
  if (arguments.size() != 5) return std::nullopt;
  const auto backend = parseSolverBackend(arguments.at(4));
  if (!backend) return std::nullopt;
  return WorkerArguments{arguments.at(2), arguments.at(3), *backend};
}

SolverExecution::Result Sle3dDllExecution::run(
    const QString& workingDir, SolverBackend backend, const Callbacks& callbacks) {
  QLibrary library(dllPath_);

  if (!library.load()) {
    return failed(callbacks, QString("Failed to load DLL: %1").arg(library.errorString()));
  }

  const QString originalDir = QDir::currentPath();
  if (!QDir::setCurrent(workingDir)) {
    return failed(callbacks, QString("Cannot change to: %1").arg(workingDir));
  }

  using SlemainFunc = void (*)(const long long* nprocs, const long long* myrank);
  using SetCallbackFunc = void (*)(void (*callback)(const char*));
  auto slemain = reinterpret_cast<SlemainFunc>(library.resolve("slemain"));
  auto setCallback =
      reinterpret_cast<SetCallbackFunc>(library.resolve("sle_set_message_callback"));

  if (!slemain || !setCallback) {
    QDir::setCurrent(originalDir);
    return failed(callbacks,
                  QString("Cannot find solver entry points: %1").arg(library.errorString()));
  }

  Result result{Outcome::Failed, "Exception during simulation"};
  const ScopedSolverEnvironment environment(backend);
  activeCallbacks = &callbacks;
  activeCancelled = &cancelled_;
  try {
    const long long nprocs = 1;
    const long long myrank = 0;
    setCallback(onSolverMessage);
    slemain(&nprocs, &myrank);
    if (cancelled_.loadRelaxed() != 0) {
      callbacks.onProgress("Simulation aborted by user.");
      result = {Outcome::Cancelled, {}};
    } else {
      result = {Outcome::Completed, {}};
    }
  } catch (...) {
    callbacks.onError(result.message);
  }
  setCallback(nullptr);
  activeCallbacks = nullptr;
  activeCancelled = nullptr;
  QDir::setCurrent(originalDir);
  return result;
}

SolverExecution::Result ProcessSolverExecution::run(
    const QString& workingDir, SolverBackend backend, const Callbacks& callbacks) {
  const QStringList candidates = solverDllCandidates(workingDir);
  QString dllPath;
  for (const QString& candidate : candidates) {
    if (QFile::exists(candidate)) {
      dllPath = QFileInfo(candidate).absoluteFilePath();
      break;
    }
  }
  if (dllPath.isEmpty()) {
    return failed(callbacks,
                  QString("SLE3D.dll not found. Searched:\n- %1\n- %2")
                      .arg(candidates.at(0), candidates.at(1)));
  }

  QTemporaryDir resultDir;
  if (!resultDir.isValid()) {
    return failed(callbacks, "Cannot create the Simulation worker result directory.");
  }

  // SLE3D's input check (solver/src code/check_input.for) opens this file at line 51,
  // keeps it only when the input is invalid (close(92) at line 1630), and deletes it
  // on valid input (line 1639). It then returns normally either way.
  const QString inputErrors = QDir(workingDir).absoluteFilePath("O-error message.dat");
  QFile::remove(inputErrors);

  const QString confirmation = resultDir.filePath("completed");
  QProcess process;
  process.setWorkingDirectory(workingDir);
  process.setProcessChannelMode(QProcess::MergedChannels);
  process.start(QCoreApplication::applicationFilePath(),
                {"--simulation-worker", dllPath, confirmation, solverBackendName(backend)});
  if (!process.waitForStarted()) {
    return failed(callbacks, process.errorString());
  }

  QByteArray pending;
  bool terminationRequested = false;
  QElapsedTimer terminationTimer;
  while (process.state() != QProcess::NotRunning) {
    if (cancelled_.loadRelaxed() != 0 && !terminationRequested) {
      terminationRequested = true;
      terminationTimer.start();
      process.terminate();
    } else if (terminationRequested && terminationTimer.elapsed() >= 5000) {
      process.kill();
    }

    process.waitForReadyRead(100);
    reportLines(process, pending, callbacks, false);
  }
  reportLines(process, pending, callbacks, true);

  if (cancelled_.loadRelaxed() != 0) {
    return {Outcome::Cancelled, {}};
  }

  const bool cleanExit =
      process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
  if (QFile::exists(inputErrors)) {
    return failed(callbacks, QString("The solver's input check failed. See %1")
                                 .arg(QDir::toNativeSeparators(inputErrors)));
  }
  if (cleanExit && QFile::exists(confirmation)) {
    return {Outcome::Completed, {}};
  }
  if (cleanExit) {
    return failed(callbacks, "The solver exited before confirming Simulation completion.");
  }
  return failed(callbacks,
                QString("Simulation worker exited abnormally: %1").arg(process.errorString()));
}

std::unique_ptr<SolverExecution> makeDefaultSolverExecution() {
  return std::make_unique<ProcessSolverExecution>();
}

int runSolverWorker(const WorkerArguments& arguments) {
  Sle3dDllExecution solver(arguments.dllPath);
  auto report = [](const QString& text) {
    std::fprintf(stdout, "%s\n", text.toUtf8().constData());
    std::fflush(stdout);
  };

  SolverExecution::Result result;
  auto worker = std::unique_ptr<QThread>(QThread::create([&] {
    result = solver.run(QDir::currentPath(), arguments.backend, {report, report});
  }));
  worker->setStackSize(64 * 1024 * 1024);
  worker->start();
  worker->wait();

  if (result.outcome == SolverExecution::Outcome::Completed &&
      !arguments.confirmationPath.isEmpty()) {
    QFile confirmation(arguments.confirmationPath);
    if (!confirmation.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
      report(confirmation.errorString());
      return 1;
    }
  }
  return result.outcome == SolverExecution::Outcome::Completed ? 0 : 1;
}

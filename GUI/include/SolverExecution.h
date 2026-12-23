#pragma once

#include <QAtomicInt>
#include <QByteArray>
#include <QMetaType>
#include <QString>
#include <QStringList>
#include <functional>
#include <memory>
#include <optional>

/** The numerical library SLE3D uses for its linear solves. */
enum class SolverBackend {
  Legacy,
  Mkl,
};

QString solverBackendName(SolverBackend backend);
/** The backend named by solverBackendName(), or nullopt for any other text. */
std::optional<SolverBackend> parseSolverBackend(const QString& name);

/**
 * Sets SLE_SOLVER for the backend and restores the previous value on destruction.
 * The variable is process-wide: use it only where one solver runs at a time,
 * such as the worker child process.
 */
class ScopedSolverEnvironment {
public:
  explicit ScopedSolverEnvironment(SolverBackend backend);
  ~ScopedSolverEnvironment();
  ScopedSolverEnvironment(const ScopedSolverEnvironment&) = delete;
  ScopedSolverEnvironment& operator=(const ScopedSolverEnvironment&) = delete;

private:
  QByteArray previous_;
  bool wasSet_;
};

class SolverExecution {
public:
  enum class Outcome {
    Completed,
    Failed,
    Cancelled,
  };

  struct Result {
    Outcome outcome{Outcome::Failed};
    QString message;
  };

  struct Callbacks {
    std::function<void(const QString& message)> onProgress;
    std::function<void(const QString& message)> onError;
  };

  virtual ~SolverExecution() = default;

  virtual Result run(const QString& workingDir, SolverBackend backend, const Callbacks& callbacks) = 0;
  virtual void cancel() = 0;
};

class Sle3dDllExecution : public SolverExecution {
public:
  explicit Sle3dDllExecution(const QString& dllPath) : dllPath_(dllPath) {}

  Result run(const QString& workingDir, SolverBackend backend, const Callbacks& callbacks) override;
  void cancel() override { cancelled_.storeRelaxed(1); }

private:
  QString dllPath_;
  QAtomicInt cancelled_{0};
};

class ProcessSolverExecution : public SolverExecution {
public:
  Result run(const QString& workingDir, SolverBackend backend, const Callbacks& callbacks) override;
  void cancel() override { cancelled_.storeRelaxed(1); }

private:
  QAtomicInt cancelled_{0};
};

std::unique_ptr<SolverExecution> makeDefaultSolverExecution();
int runSolverWorker(const QString& dllPath, const QString& confirmationPath, SolverBackend backend);

struct WorkerArguments {
  QString dllPath;
  QString confirmationPath;
  SolverBackend backend;
};
/** Parses `<program> --simulation-worker <dll> <confirmation> <backend>`; nullopt for any other shape. */
std::optional<WorkerArguments> parseWorkerArguments(const QStringList& arguments);

Q_DECLARE_METATYPE(SolverExecution::Result)

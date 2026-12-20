#pragma once

#include <QAtomicInt>
#include <QMetaType>
#include <QString>
#include <functional>
#include <memory>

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

  virtual Result run(const QString& workingDir, const Callbacks& callbacks) = 0;
  virtual void cancel() = 0;
};

class Sle3dDllExecution : public SolverExecution {
public:
  explicit Sle3dDllExecution(const QString& dllPath) : dllPath_(dllPath) {}

  Result run(const QString& workingDir, const Callbacks& callbacks) override;
  void cancel() override { cancelled_.storeRelaxed(1); }

private:
  QString dllPath_;
  QAtomicInt cancelled_{0};
};

class ProcessSolverExecution : public SolverExecution {
public:
  Result run(const QString& workingDir, const Callbacks& callbacks) override;
  void cancel() override { cancelled_.storeRelaxed(1); }

private:
  QAtomicInt cancelled_{0};
};

std::unique_ptr<SolverExecution> makeDefaultSolverExecution();
int runSolverWorker(const QString& dllPath, const QString& confirmationPath);

Q_DECLARE_METATYPE(SolverExecution::Result)

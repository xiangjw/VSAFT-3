#include "SolverRunner.h"
#include <QDir>
#include <QLibrary>

namespace {
// The message callback is a bare function pointer, so the run in progress has to be
// reachable from a static. SLE3D has no threads of its own: the callback
// always arrives on the thread that called slemain().
const SolverRunner::Callbacks* activeCallbacks = nullptr;
const QAtomicInt* activeCancelled = nullptr;

void onSolverMessage(const char* msg) {
  if (activeCallbacks && activeCancelled->loadRelaxed() == 0) {
    activeCallbacks->onProgress(QString::fromLocal8Bit(msg));
  }
}
} // namespace

bool Sle3dDllRunner::run(const QString& workingDir, const Callbacks& callbacks) {
  QLibrary library(dllPath_);

  if (!library.load()) {
    callbacks.onError(QString("Failed to load DLL: %1").arg(library.errorString()));
    return false;
  }

  // SLE3D reads and writes its files relative to the current directory.
  const QString origDir = QDir::currentPath();
  if (!QDir::setCurrent(workingDir)) {
    callbacks.onError(QString("Cannot change to: %1").arg(workingDir));
    return false;
  }

  // Fortran is built with 64-bit default integers and passes by reference.
  using SlemainFunc = void (*)(const long long* nprocs, const long long* myrank);
  using SetCallbackFunc = void (*)(void (*callback)(const char*));
  auto slemain = reinterpret_cast<SlemainFunc>(library.resolve("slemain"));
  auto setCallback =
      reinterpret_cast<SetCallbackFunc>(library.resolve("sle_set_message_callback"));

  if (!slemain || !setCallback) {
    callbacks.onError(QString("Cannot find solver entry points: %1").arg(library.errorString()));
    QDir::setCurrent(origDir);
    return false;
  }

  bool completed = false;
  activeCallbacks = &callbacks;
  activeCancelled = &cancelled_;
  try {
    const long long nprocs = 1, myrank = 0;
    setCallback(onSolverMessage);
    slemain(&nprocs, &myrank);

    completed = cancelled_.loadRelaxed() == 0;
    if (!completed) {
      callbacks.onProgress("Simulation aborted by user.");
    }
  } catch (...) {
    callbacks.onError("Exception during simulation");
  }
  setCallback(nullptr);
  activeCallbacks = nullptr;
  activeCancelled = nullptr;

  QDir::setCurrent(origDir);
  return completed;
}

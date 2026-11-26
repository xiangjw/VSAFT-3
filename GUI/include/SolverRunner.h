#pragma once

#include <QString>
#include <functional>

/**
 * @brief Seam between the GUI and the SLE3D solver.
 *
 * Hides how the solver is loaded (QLibrary), how it is started (chdir into
 * the run directory) and how its output is delivered (a static callback).
 * The GUI depends only on this interface, so a fake can stand in for the
 * real DLL in tests.
 */
class SolverRunner {
public:
  struct Callbacks {
    std::function<void(const QString& message)> onProgress;
    std::function<void(const QString& message)> onError;
  };

  virtual ~SolverRunner() = default;

  /**
   * Runs one simulation in workingDir and blocks until it ends.
   * Returns true when the solver completes without being cancelled.
   */
  virtual bool run(const QString& workingDir, const Callbacks& callbacks) = 0;

  /** Asks a run() in progress to stop. Callable from another thread. */
  virtual void cancel() = 0;
};

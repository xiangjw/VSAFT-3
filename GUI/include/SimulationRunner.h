#pragma once

#include "SolverRunner.h"
#include <QDialog>
#include <QThread>
#include <memory>

class QTextBrowser;
class QDialogButtonBox;
class QProcess;
class QTemporaryDir;

/**
 * @brief Runs a SolverRunner on a worker thread and turns its callbacks into
 * signals for the GUI thread.
 */
class SolverWorker : public QObject {
  Q_OBJECT

public:
  SolverWorker(SolverRunner* solver, const QString& workingDir)
    : solver_(solver), workingDir_(workingDir) {}

public slots:
  void run();

signals:
  void finished(bool success);
  void error(const QString& message);
  void progress(const QString& message);

private:
  SolverRunner* solver_;
  QString workingDir_;
};

/**
 * @brief Dialog for running and monitoring SLE3D simulations
 * Shows real-time progress and allows user abort
 */
class SimulationRunner : public QDialog {
  Q_OBJECT

public:
  explicit SimulationRunner(const QString& workingDirectory,
                            QWidget* parent = nullptr);
  /** Runs the given solver instead of looking up SLE3D.dll. Used by tests. */
  SimulationRunner(const QString& workingDirectory,
                   std::unique_ptr<SolverRunner> solver,
                   QWidget* parent = nullptr);
  ~SimulationRunner() override;

  bool wasSuccessful() const { return success_; }

signals:
  void simulationCompleted(bool success);

private slots:
  void reject() override;
  void onAbort();
  void onFinished(bool success);
  void onError(const QString& error);
  void onProgress(const QString& message) const;

private:
  void startSimulation();
  void startSolverProcess(const QString& dllPath);
  void cleanup();

  QTextBrowser* outputBrowser_;
  QDialogButtonBox* buttonBox_;
  QString workingDir_;

  // solver_ is declared first so it outlives the thread that uses it.
  std::unique_ptr<SolverRunner> solver_;
  std::unique_ptr<QThread> workerThread_;
  SolverWorker* worker_{nullptr};
  QProcess* process_{nullptr};
  std::unique_ptr<QTemporaryDir> workerResultDir_;
  bool success_{false};
  bool running_{false};
  bool abortRequested_{false};
};

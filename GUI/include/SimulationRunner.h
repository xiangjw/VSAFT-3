#pragma once

#include "SolverExecution.h"
#include <QDialog>
#include <QElapsedTimer>
#include <QThread>
#include <QTimer>
#include <memory>

class QTextBrowser;
class QDialogButtonBox;
class QLabel;
class QProgressBar;
class QPushButton;

/**
 * @brief Runs a SolverExecution on a worker thread and turns its callbacks into
 * signals for the GUI thread.
 */
class SolverWorker : public QObject {
  Q_OBJECT

public:
  SolverWorker(SolverExecution* solver, const QString& workingDir, SolverBackend backend)
    : solver_(solver), workingDir_(workingDir), backend_(backend) {}

public slots:
  void run();

signals:
  void finished(const SolverExecution::Result& result);
  void error(const QString& message);
  void progress(const QString& message);

private:
  SolverExecution* solver_;
  QString workingDir_;
  SolverBackend backend_;
};

/**
 * @brief Dialog for running and monitoring SLE3D simulations.
 * Shows real-time progress and allows user abort.
 */
class SimulationRunner : public QDialog {
  Q_OBJECT

public:
  SimulationRunner(const QString& workingDirectory, SolverBackend backend,
                   QWidget* parent = nullptr);
  /** Runs the given execution instead of creating the default one. Used by tests. */
  SimulationRunner(const QString& workingDirectory, SolverBackend backend,
                   std::unique_ptr<SolverExecution> solver,
                   QWidget* parent = nullptr);
  ~SimulationRunner() override;

  bool wasSuccessful() const { return success_; }

signals:
  void simulationCompleted(bool success);

private slots:
  void reject() override;
  void onAbort();
  void onFinished(const SolverExecution::Result& result);
  void onError(const QString& error);
  void onProgress(const QString& message) const;

private:
  void startSimulation();
  void cleanup();
  void showElapsed() const;
  QString inputErrorFile() const;

  QTextBrowser* outputBrowser_;
  QProgressBar* progressBar_;
  QLabel* elapsedLabel_;
  QPushButton* openErrorsButton_;
  QTimer elapsedTick_;
  QElapsedTimer elapsed_;
  QDialogButtonBox* buttonBox_;
  QString workingDir_;
  SolverBackend backend_;

  std::unique_ptr<SolverExecution> solver_;
  std::unique_ptr<QThread> workerThread_;
  SolverWorker* worker_{nullptr};
  bool success_{false};
  bool running_{false};
  bool abortRequested_{false};
};

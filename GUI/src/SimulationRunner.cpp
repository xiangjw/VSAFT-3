#include "SimulationRunner.h"
#include <QVBoxLayout>
#include <QTextBrowser>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QDir>
#include <QCoreApplication>
#include <QScrollBar>

SimulationRunner::SimulationRunner(const QString& workingDirectory, QWidget* parent)
  : SimulationRunner(workingDirectory, nullptr, parent) {}

SimulationRunner::SimulationRunner(const QString& workingDirectory,
                                   std::unique_ptr<SolverRunner> solver,
                                   QWidget* parent)
  : QDialog(parent), workingDir_(workingDirectory), solver_(std::move(solver)) {
  setWindowTitle("SLE3D Simulation");
  setMinimumSize(1000, 600);
  setModal(true);

  auto* layout = new QVBoxLayout(this);

  // Output browser
  outputBrowser_ = new QTextBrowser(this);
  outputBrowser_->setFont(QFont("Consolas", 9));
  outputBrowser_->setReadOnly(true);
  layout->addWidget(outputBrowser_);

  // Buttons
  buttonBox_ = new QDialogButtonBox(
      QDialogButtonBox::Abort | QDialogButtonBox::Close, this);
  buttonBox_->button(QDialogButtonBox::Close)->setEnabled(false);

  connect(buttonBox_, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(buttonBox_->button(QDialogButtonBox::Abort),
          &QPushButton::clicked, this, &SimulationRunner::onAbort);

  layout->addWidget(buttonBox_);

  // Auto-start simulation
  QMetaObject::invokeMethod(this, &SimulationRunner::startSimulation,
                            Qt::QueuedConnection);
}

SimulationRunner::~SimulationRunner() {
  cleanup();
}

void SimulationRunner::startSimulation() {
  outputBrowser_->append(QString("Working directory: %1\n").arg(workingDir_));

  if (!solver_) {
    // Find SLE3D.dll
    QString dllPath = QCoreApplication::applicationDirPath() + "/SLE3D.dll";
    if (!QFile::exists(dllPath)) {
      dllPath = workingDir_ + "/SLE3D.dll";
    }

    if (!QFile::exists(dllPath)) {
      onError(QString("SLE3D.dll not found. Searched:\n"
                  "- %1\n- %2")
              .arg(QCoreApplication::applicationDirPath() + "/SLE3D.dll")
              .arg(workingDir_ + "/SLE3D.dll"));
      onFinished(false);
      return;
    }

    outputBrowser_->append(QString("Loading: %1\n").arg(dllPath));
    solver_ = std::make_unique<Sle3dDllRunner>(dllPath);
  }

  // Create worker thread
  workerThread_ = std::make_unique<QThread>();
  workerThread_->setStackSize(64 * 1024 * 1024); // 64 MB — SLE3D uses deep recursion
  worker_ = new SolverWorker(solver_.get(), workingDir_);
  worker_->moveToThread(workerThread_.get());

  connect(workerThread_.get(), &QThread::started,
          worker_, &SolverWorker::run);
  connect(worker_, &SolverWorker::finished,
          this, &SimulationRunner::onFinished);
  connect(worker_, &SolverWorker::error,
          this, &SimulationRunner::onError);
  connect(worker_, &SolverWorker::progress,
          this, &SimulationRunner::onProgress);
  connect(workerThread_.get(), &QThread::finished,
          worker_, &QObject::deleteLater);

  running_ = true;
  workerThread_->start();
  outputBrowser_->append("Simulation started...\n");
}

void SimulationRunner::onProgress(const QString& message) const {
  outputBrowser_->append(message);
  outputBrowser_->verticalScrollBar()->setValue(
      outputBrowser_->verticalScrollBar()->maximum());
}

void SimulationRunner::onFinished(const bool success) {
  running_ = false;
  success_ = success;

  // Stop the thread's event loop now that the worker has returned.
  // Without this, QThread::exec() keeps spinning and the destructor crashes.
  if (workerThread_) {
    workerThread_->quit();
  }

  buttonBox_->button(QDialogButtonBox::Abort)->setEnabled(false);
  buttonBox_->button(QDialogButtonBox::Close)->setEnabled(true);

  if (success) {
    outputBrowser_->append("\n✓ Simulation completed successfully!");
  }

  emit simulationCompleted(success);
}

void SimulationRunner::onError(const QString& error) {
  running_ = false;
  success_ = false;

  // Same — stop the event loop on the error path too.
  if (workerThread_) {
    workerThread_->quit();
  }

  outputBrowser_->append(QString("\n✗ Error: %1").arg(error));
  buttonBox_->button(QDialogButtonBox::Abort)->setEnabled(false);
  buttonBox_->button(QDialogButtonBox::Close)->setEnabled(true);
}

void SimulationRunner::onAbort() {
  if (running_) {
    outputBrowser_->append("\nAbort requested...");
    solver_->cancel();
    buttonBox_->button(QDialogButtonBox::Abort)->setEnabled(false);

    if (workerThread_) {
      workerThread_->quit();
      if (!workerThread_->wait(5000)) {
        workerThread_->terminate();
        workerThread_->wait(1000);
      }
    }
  }
}

void SimulationRunner::cleanup() {
  // Use isRunning() rather than the running_ flag — the thread may still be
  // alive in its event loop even after the worker slot has returned and
  // running_ has been cleared to false.
  if (workerThread_ && workerThread_->isRunning()) {
    solver_->cancel();
    workerThread_->quit();
    if (!workerThread_->wait(5000)) {
      workerThread_->terminate();
      workerThread_->wait(2000);
    }
  }
}

void SolverWorker::run() {
  SolverRunner::Callbacks callbacks{
      [this](const QString& message) { emit progress(message); },
      [this](const QString& message) { emit error(message); }};
  emit finished(solver_->run(workingDir_, callbacks));
}

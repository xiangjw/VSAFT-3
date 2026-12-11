#include "SimulationRunner.h"
#include <QVBoxLayout>
#include <QTextBrowser>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QDir>
#include <QCoreApplication>
#include <QScrollBar>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>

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

  connect(buttonBox_->button(QDialogButtonBox::Close), &QPushButton::clicked,
          this, &SimulationRunner::reject);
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

  running_ = true;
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
    startSolverProcess(QFileInfo(dllPath).absoluteFilePath());
    return;
  }

  // Create worker thread
  workerThread_ = std::make_unique<QThread>();
  workerThread_->setStackSize(64 * 1024 * 1024); // 64 MB — SLE3D uses deep recursion
  worker_ = new SolverWorker(solver_.get(), workingDir_);
  worker_->moveToThread(workerThread_.get());

  connect(workerThread_.get(), &QThread::started,
          worker_, &SolverWorker::run, Qt::QueuedConnection);
  connect(worker_, &SolverWorker::finished,
          this, &SimulationRunner::onFinished);
  connect(worker_, &SolverWorker::error,
          this, &SimulationRunner::onError);
  connect(worker_, &SolverWorker::progress,
          this, &SimulationRunner::onProgress);
  connect(workerThread_.get(), &QThread::finished,
          worker_, &QObject::deleteLater);

  workerThread_->start();
  outputBrowser_->append("Simulation started...\n");
}

void SimulationRunner::startSolverProcess(const QString& dllPath) {
  workerResultDir_ = std::make_unique<QTemporaryDir>();
  if (!workerResultDir_->isValid()) {
    onError(tr("Cannot create the Simulation worker result directory."));
    onFinished(false);
    return;
  }
  const QString confirmation = workerResultDir_->filePath("completed");
  // Keep the DLL's working directory, callbacks and Fortran runtime in the
  // child so a forced shutdown cannot interrupt the GUI process's runtime.
  process_ = new QProcess(this);
  process_->setWorkingDirectory(workingDir_);
  process_->setProcessChannelMode(QProcess::MergedChannels);
  auto drain = [this](bool final) {
    while (process_->canReadLine() || (final && process_->bytesAvailable())) {
      onProgress(QString::fromUtf8(process_->readLine()).trimmed());
    }
  };
  connect(process_, &QProcess::readyReadStandardOutput, this, [drain] { drain(false); });
  connect(process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
    if (!abortRequested_) onError(process_->errorString());
    if (error == QProcess::FailedToStart) onFinished(false);
  });
  connect(process_, &QProcess::finished, this, [this, drain, confirmation](int code, QProcess::ExitStatus status) {
    drain(true);
    const bool cleanExit = code == 0 && status == QProcess::NormalExit;
    const bool confirmed = QFile::exists(confirmation);
    if (cleanExit && !confirmed && !abortRequested_) {
      onError(tr("The solver exited before confirming Simulation completion."));
    }
    onFinished(cleanExit && confirmed);
  });
  process_->start(QCoreApplication::applicationFilePath(), {"--simulation-worker", dllPath, confirmation});
  outputBrowser_->append("Simulation started...\n");
}

void SimulationRunner::onProgress(const QString& message) const {
  outputBrowser_->append(message);
  outputBrowser_->verticalScrollBar()->setValue(
      outputBrowser_->verticalScrollBar()->maximum());
}

void SimulationRunner::onFinished(const bool success) {
  if (!running_) return;
  running_ = false;
  success_ = success && !abortRequested_;

  // Stop the thread's event loop now that the worker has returned.
  // Without this, QThread::exec() keeps spinning and the destructor crashes.
  if (workerThread_) {
    workerThread_->quit();
  }

  buttonBox_->button(QDialogButtonBox::Abort)->setEnabled(false);
  buttonBox_->button(QDialogButtonBox::Close)->setEnabled(true);

  if (success_) {
    outputBrowser_->append("\n✓ Simulation completed successfully!");
  }

  emit simulationCompleted(success_);
}

void SimulationRunner::onError(const QString& error) {
  outputBrowser_->append(QString("\n✗ Error: %1").arg(error));
}

void SimulationRunner::reject() {
  if (buttonBox_->button(QDialogButtonBox::Close)->isEnabled())
    QDialog::reject();
}

void SimulationRunner::onAbort() {
  if (running_ && !abortRequested_) {
    abortRequested_ = true;
    outputBrowser_->append("\nAbort requested...");
    buttonBox_->button(QDialogButtonBox::Abort)->setEnabled(false);
    if (process_) {
      process_->terminate();
      QTimer::singleShot(5000, this, [this] {
        if (process_->state() != QProcess::NotRunning) process_->kill();
      });
      return;
    }
    solver_->cancel();
  }
}

void SimulationRunner::cleanup() {
  if (process_) {
    process_->disconnect(this);
    if (process_->state() != QProcess::NotRunning) {
      process_->kill();
      process_->waitForFinished();
    }
  }
  // Use isRunning() rather than the running_ flag — the thread may still be
  // alive in its event loop even after the worker slot has returned and
  // running_ has been cleared to false.
  if (workerThread_ && workerThread_->isRunning()) {
    solver_->cancel();
    workerThread_->quit();
    workerThread_->wait();
  }
}

void SolverWorker::run() {
  SolverRunner::Callbacks callbacks{
      [this](const QString& message) { emit progress(message); },
      [this](const QString& message) { emit error(message); }};
  emit finished(solver_->run(workingDir_, callbacks));
}

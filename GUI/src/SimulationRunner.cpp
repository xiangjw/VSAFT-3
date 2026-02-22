#include "SimulationRunner.h"
#include <QVBoxLayout>
#include <QTextBrowser>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QDir>
#include <QCoreApplication>
#include <QScrollBar>

SLE3DWorker* SLE3DWorker::instance_ = nullptr;

SimulationRunner::SimulationRunner(const QString& workingDirectory, QWidget* parent)
  : QDialog(parent), workingDir_(workingDirectory) {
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

  abortFlag_.storeRelaxed(0);

  // Auto-start simulation
  QMetaObject::invokeMethod(this, &SimulationRunner::startSimulation,
                            Qt::QueuedConnection);
}

SimulationRunner::~SimulationRunner() {
  cleanup();
}

void SimulationRunner::startSimulation() {
  outputBrowser_->append(QString("Working directory: %1\n").arg(workingDir_));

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
    return;
  }

  outputBrowser_->append(QString("Loading: %1\n").arg(dllPath));

  // Create worker thread
  workerThread_ = std::make_unique<QThread>();
  workerThread_->setStackSize(64 * 1024 * 1024); // 64 MB — SLE3D uses deep recursion
  worker_ = new SLE3DWorker(dllPath, workingDir_, &abortFlag_);
  worker_->moveToThread(workerThread_.get());

  connect(workerThread_.get(), &QThread::started,
          worker_, &SLE3DWorker::run);
  connect(worker_, &SLE3DWorker::finished,
          this, &SimulationRunner::onFinished);
  connect(worker_, &SLE3DWorker::error,
          this, &SimulationRunner::onError);
  connect(worker_, &SLE3DWorker::progress,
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
    abortFlag_.storeRelaxed(1);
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
    abortFlag_.storeRelaxed(1);
    workerThread_->quit();
    if (!workerThread_->wait(5000)) {
      workerThread_->terminate();
      workerThread_->wait(2000);
    }
  }
}

// Worker implementation
SLE3DWorker::SLE3DWorker(const QString& dllPath,
                         const QString& workingDir,
                         QAtomicInt* abortFlag)
  : dllPath_(dllPath)
    , workingDir_(workingDir)
    , abortFlag_(abortFlag) {
  instance_ = this;
}

void SLE3DWorker::run() {
  QLibrary library(dllPath_);

  if (!library.load()) {
    emit error(QString("Failed to load DLL: %1").arg(library.errorString()));
    emit finished(false);
    return;
  }

  // Change directory
  QString origDir = QDir::currentPath();
  if (!QDir::setCurrent(workingDir_)) {
    emit error(QString("Cannot change to: %1").arg(workingDir_));
    emit finished(false);
    return;
  }

  // Resolve slemain function
  using SlemainFunc = void(*)(void (*callback)(const char*));
  auto slemain = reinterpret_cast<SlemainFunc>(library.resolve("slemain"));

  if (!slemain) {
    emit error(QString("Cannot find slemain: %1").arg(library.errorString()));
    QDir::setCurrent(origDir);
    emit finished(false);
    return;
  }

  // Run simulation
  try {
    slemain(messageCallback);

    bool aborted = (abortFlag_->loadRelaxed() != 0);
    if (aborted) {
      emit progress("Simulation aborted by user.");
    }
    emit finished(!aborted);
  } catch (...) {
    emit error("Exception during simulation");
    emit finished(false);
  }

  QDir::setCurrent(origDir);
  instance_ = nullptr;
}

void SLE3DWorker::messageCallback(const char* msg) {
  if (instance_ && instance_->abortFlag_->loadRelaxed() == 0) {
    emit instance_->progress(QString::fromLocal8Bit(msg));
  }
}
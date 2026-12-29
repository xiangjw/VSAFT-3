#include "SimulationRunner.h"
#include "DialogSizing.h"

#include <QApplication>
#include <QDialogButtonBox>
#include <QMetaType>
#include <QPushButton>
#include <QScrollBar>
#include <QTextBrowser>
#include <QVBoxLayout>

SimulationRunner::SimulationRunner(const QString& workingDirectory, SolverBackend backend,
                                   QWidget* parent)
  : SimulationRunner(workingDirectory, backend, nullptr, parent) {}

SimulationRunner::SimulationRunner(const QString& workingDirectory, SolverBackend backend,
                                   std::unique_ptr<SolverExecution> solver,
                                   QWidget* parent)
  : QDialog(parent), workingDir_(workingDirectory), backend_(backend),
    solver_(std::move(solver)) {
  qRegisterMetaType<SolverExecution::Result>();
  setWindowTitle("SLE3D Simulation");
  setWindowIcon(QApplication::windowIcon());  // the program icon, not the parent window's
  setMinimumSize(640, 360);
  DialogSizing::rememberSize(this, "SolverRun", QSize(760, 440));
  setModal(true);

  auto* layout = new QVBoxLayout(this);

  outputBrowser_ = new QTextBrowser(this);
  outputBrowser_->setFont(QFont("Consolas", 9));
  outputBrowser_->setReadOnly(true);
  layout->addWidget(outputBrowser_);

  buttonBox_ = new QDialogButtonBox(
      QDialogButtonBox::Abort | QDialogButtonBox::Close, this);
  buttonBox_->button(QDialogButtonBox::Close)->setEnabled(false);

  connect(buttonBox_->button(QDialogButtonBox::Close), &QPushButton::clicked,
          this, &SimulationRunner::reject);
  connect(buttonBox_->button(QDialogButtonBox::Abort),
          &QPushButton::clicked, this, &SimulationRunner::onAbort);

  layout->addWidget(buttonBox_);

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
    solver_ = makeDefaultSolverExecution();
  }

  workerThread_ = std::make_unique<QThread>();
  workerThread_->setStackSize(64 * 1024 * 1024);
  worker_ = new SolverWorker(solver_.get(), workingDir_, backend_);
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

void SimulationRunner::onProgress(const QString& message) const {
  outputBrowser_->append(message);
  outputBrowser_->verticalScrollBar()->setValue(
      outputBrowser_->verticalScrollBar()->maximum());
}

void SimulationRunner::onFinished(const SolverExecution::Result& result) {
  if (!running_) return;
  running_ = false;
  success_ = result.outcome == SolverExecution::Outcome::Completed;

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
    solver_->cancel();
  }
}

void SimulationRunner::cleanup() {
  if (workerThread_ && workerThread_->isRunning()) {
    solver_->cancel();
    workerThread_->quit();
    workerThread_->wait();
  }
}

void SolverWorker::run() {
  bool errorReported = false;
  SolverExecution::Callbacks callbacks{
      [this](const QString& message) { emit progress(message); },
      [this, &errorReported](const QString& message) {
        errorReported = true;
        emit error(message);
      }};
  const auto result = solver_->run(workingDir_, backend_, callbacks);
  if (!errorReported && result.outcome == SolverExecution::Outcome::Failed &&
      !result.message.isEmpty()) {
    emit error(result.message);
  }
  emit finished(result);
}

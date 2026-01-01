##pragma once

#include <QDialog>
#include <QLibrary>
#include <QThread>
#include <QAtomicInt>
#include <memory>

class QTextBrowser;
class QDialogButtonBox;

/**
 * @brief Worker thread for running SLE3D simulations
 * Loads SLE3D.dll dynamically and executes slemain() in background thread
 */
class SLE3DWorker : public QObject {
    Q_OBJECT

public:
    explicit SLE3DWorker(const QString& dllPath,
        const QString& workingDir,
        QAtomicInt* abortFlag);
    ~SLE3DWorker() override = default;

public slots:
    void run();

signals:
    void finished(bool success);
    void error(const QString& message);
    void progress(const QString& message);

private:
    static void messageCallback(const char* msg);
    static SLE3DWorker* instance_;

    QString dllPath_;
    QString workingDir_;
    QAtomicInt* abortFlag_;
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
    ~SimulationRunner() override;

    bool wasSuccessful() const { return success_; }

signals:
    void simulationCompleted(bool success);

private slots:
    void onAbort();
    void onFinished(bool success);
    void onError(const QString& error);
    void onProgress(const QString& message);

private:
    void startSimulation();
    void cleanup();

    QTextBrowser* outputBrowser_;
    QDialogButtonBox* buttonBox_;
    QString workingDir_;

    std::unique_ptr<QLibrary> sle3dLibrary_;
    std::unique_ptr<QThread> workerThread_;
    SLE3DWorker* worker_{ nullptr };
    QAtomicInt abortFlag_;
    bool success_{ false };
    bool running_{ false };
};

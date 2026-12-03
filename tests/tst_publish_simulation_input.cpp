// publishStagedFiles: the replace step of a Simulation input export, without a Project.
#include <QtTest/QtTest>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include "../Module/src/SimulationInput.h"

class TstPublishSimulationInput : public QObject {
  Q_OBJECT
  static void write(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(bytes);
  }
  static QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<unreadable>");
  }

private slots:
  void replacesExistingAndAddsNewFiles() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    write(staging.filePath("a.dat"), "new a");
    write(staging.filePath("b.dat"), "new b");
    write(dest.filePath("a.dat"), "old a");
    std::string error;
    QVERIFY2(Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error),
             error.c_str());
    QCOMPARE(read(dest.filePath("a.dat")), QByteArray("new a"));
    QCOMPARE(read(dest.filePath("b.dat")), QByteArray("new b"));
  }
  void directoryInTheWayFailsBeforeReplacingAnything() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    write(staging.filePath("a.dat"), "new a");
    write(staging.filePath("b.dat"), "new b");
    write(dest.filePath("a.dat"), "old a");
    QVERIFY(QDir(dest.path()).mkdir("b.dat"));
    std::string error;
    QVERIFY(!Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error));
    QVERIFY(QString::fromStdString(error).contains("b.dat"));
    QCOMPARE(read(dest.filePath("a.dat")), QByteArray("old a")); // untouched: checked up front
  }
};

QTEST_GUILESS_MAIN(TstPublishSimulationInput)
#include "tst_publish_simulation_input.moc"

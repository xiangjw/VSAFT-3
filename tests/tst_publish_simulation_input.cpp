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
  // Publishing is atomic per file, not per set: a failure after the first commit leaves old and new mixed.
  // The error must say so, and the files not yet reached must stay untouched.
  void failureAfterFirstCommitLeavesMixedFilesAndSaysSo() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    for (const char* name : {"a.dat", "b.dat", "c.dat"}) {
      write(staging.filePath(name), QByteArray("new ") + name);
      write(dest.filePath(name), QByteArray("old ") + name);
    }
    QVERIFY(QFile::setPermissions(dest.filePath("b.dat"), QFileDevice::ReadOwner)); // cannot be replaced
    std::string error;
    const bool published = Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error);
    QFile::setPermissions(dest.filePath("b.dat"), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    QVERIFY2(!published, "replacing a read-only target should fail");
    const auto message = QString::fromStdString(error);
    QVERIFY2(message.contains("b.dat"), error.c_str());
    QVERIFY2(message.contains("earlier files may already have been replaced"), error.c_str());
    QCOMPARE(read(dest.filePath("a.dat")), QByteArray("new a.dat")); // committed before the failure
    QCOMPARE(read(dest.filePath("b.dat")), QByteArray("old b.dat"));
    QCOMPARE(read(dest.filePath("c.dat")), QByteArray("old c.dat")); // never reached
  }
};

QTEST_GUILESS_MAIN(TstPublishSimulationInput)
#include "tst_publish_simulation_input.moc"

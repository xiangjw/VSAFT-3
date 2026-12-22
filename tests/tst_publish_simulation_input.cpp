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
  // A commit step that fails on calls first..last (1-based, publish and restore passes share the count).
  static Module::CommitFile failing(int first, int last, int* calls) {
    return [=](const QString& source, const QString& target) {
      if (++*calls >= first && *calls <= last) return false;
      return QFile::exists(target) ? QFile::remove(target) && QFile::copy(source, target) : QFile::copy(source, target);
    };
  }
  // The replace step is all or nothing: a failure after earlier files committed restores the old files,
  // removes the files that were new, and says the Simulation input is unchanged.
  void failureAfterEarlierCommitsRestoresTheOldInput() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    for (const char* name : {"a.dat", "b.dat", "c.dat"}) write(staging.filePath(name), QByteArray("new ") + name);
    write(dest.filePath("b.dat"), "old b.dat");
    write(dest.filePath("c.dat"), "old c.dat");
    int calls = 0;
    std::string error;
    QVERIFY(!Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error,
                                        failing(3, 3, &calls))); // a.dat and b.dat commit, c.dat fails
    const auto message = QString::fromStdString(error);
    QVERIFY2(message.contains("c.dat") && message.contains("unchanged"), error.c_str());
    QVERIFY(!QFile::exists(dest.filePath("a.dat"))); // was new: removed again
    QCOMPARE(read(dest.filePath("b.dat")), QByteArray("old b.dat"));
    QCOMPARE(read(dest.filePath("c.dat")), QByteArray("old c.dat"));
  }
  void failedRestoreNamesTheFilesLeftMixed() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    for (const char* name : {"a.dat", "b.dat"}) {
      write(staging.filePath(name), QByteArray("new ") + name);
      write(dest.filePath(name), QByteArray("old ") + name);
    }
    int calls = 0;
    std::string error;
    QVERIFY(!Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error,
                                        failing(2, 1 << 30, &calls))); // a.dat commits, b.dat fails, restores fail
    const auto message = QString::fromStdString(error);
    QVERIFY2(message.contains("mixed") && message.contains("a.dat"), error.c_str());
    QVERIFY2(!message.contains("unchanged"), error.c_str());
  }
  // The real commit step: a read-only target cannot be replaced, and the earlier file is put back.
  void readOnlyTargetFailsAndRestoresEarlierFiles() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    for (const char* name : {"a.dat", "b.dat", "c.dat"}) {
      write(staging.filePath(name), QByteArray("new ") + name);
      write(dest.filePath(name), QByteArray("old ") + name);
    }
    QVERIFY(QFile::setPermissions(dest.filePath("b.dat"), QFileDevice::ReadOwner));
    std::string error;
    const bool published = Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error);
    QFile::setPermissions(dest.filePath("b.dat"), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    QVERIFY2(!published, "replacing a read-only target should fail");
    const auto message = QString::fromStdString(error);
    QVERIFY2(message.contains("b.dat") && message.contains("unchanged"), error.c_str());
    for (const char* name : {"a.dat", "b.dat", "c.dat"}) QCOMPARE(read(dest.filePath(name)), QByteArray("old ") + name);
  }
};

QTEST_GUILESS_MAIN(TstPublishSimulationInput)
#include "tst_publish_simulation_input.moc"

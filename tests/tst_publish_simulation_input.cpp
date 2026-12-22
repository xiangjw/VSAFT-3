// publishStagedFiles: the replace step of a Simulation input export, without a Project.
#include <QtTest/QtTest>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QTemporaryDir>
#include "../Module/src/SimulationInput.h"
#ifdef Q_OS_WIN
#include <windows.h>
#endif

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
  static bool copyOver(const QString& source, const QString& target) {
    return (!QFile::exists(target) || QFile::remove(target)) && QFile::copy(source, target);
  }
  // A commit step that fails on calls first..last (1-based, publish and restore passes share the count).
  static Module::CommitFile failing(int first, int last, int* calls) {
    return [=](const QString& source, const QString& target) {
      return !(++*calls >= first && *calls <= last) && copyOver(source, target);
    };
  }
  // Rollback is best effort (.scratch/spec-simulation-publication-and-material-policy.md, "Rollback is best
  // effort"). The replace step is all or nothing: a failure after earlier files committed restores the old files,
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
  // The restore of one earlier file fails too: the message names only the file left mixed.
  void partialRestoreNamesOnlyTheFileLeftMixed() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    for (const char* name : {"a.dat", "b.dat", "c.dat"}) {
      write(staging.filePath(name), QByteArray("new ") + name);
      write(dest.filePath(name), QByteArray("old ") + name);
    }
    int calls = 0;
    // Calls 1-2 publish a and b, call 3 fails on c, call 4 restores a, call 5 fails to restore b.
    const Module::CommitFile commit = [&calls](const QString& source, const QString& target) {
      return ++calls != 3 && calls != 5 && copyOver(source, target);
    };
    std::string error;
    QVERIFY(!Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error, commit));
    const auto message = QString::fromStdString(error);
    QVERIFY2(message.contains("mixed") && message.contains("b.dat"), error.c_str());
    QVERIFY2(!message.contains("a.dat"), error.c_str());
    QCOMPARE(read(dest.filePath("a.dat")), QByteArray("old a.dat")); // restored
    QCOMPARE(read(dest.filePath("b.dat")), QByteArray("new b.dat")); // its restore failed, so it stays new
    QCOMPARE(read(dest.filePath("c.dat")), QByteArray("old c.dat"));
  }
  // The backup folder is a temporary artifact: gone after success and after a rollback, even for a direct caller.
  void backupFolderIsRemovedAfterPublishing() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    write(staging.filePath("a.dat"), "new a");
    write(staging.filePath("b.dat"), "new b");
    write(dest.filePath("a.dat"), "old a");
    std::string error;
    QVERIFY2(Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error),
             error.c_str());
    QVERIFY(!QDir(staging.filePath(".backup")).exists());
    write(dest.filePath("a.dat"), "old a");
    int calls = 0;
    QVERIFY(!Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error,
                                        failing(2, 2, &calls)));
    QVERIFY(!QDir(staging.filePath(".backup")).exists());
    QVERIFY(QDir(staging.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden).isEmpty());
  }
  // A staging directory that already holds a .backup folder keeps it: the publish step works in its own folder.
  void existingBackupFolderInStagingSurvives() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    QVERIFY(QDir(staging.path()).mkpath(".backup"));
    write(staging.filePath(".backup/keep.txt"), "caller's file");
    write(staging.filePath("a.dat"), "new a");
    write(dest.filePath("a.dat"), "old a");
    std::string error;
    QVERIFY2(Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error),
             error.c_str());
    QCOMPARE(read(dest.filePath("a.dat")), QByteArray("new a"));
    QCOMPARE(read(staging.filePath(".backup/keep.txt")), QByteArray("caller's file"));
  }
  // Two files whose restore fails are listed in sorted order, and the message says the rest were restored.
  void mixedFilesAreListedSorted() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    for (const char* name : {"a.dat", "b.dat", "c.dat"}) {
      write(staging.filePath(name), QByteArray("new ") + name);
      write(dest.filePath(name), QByteArray("old ") + name);
    }
    int calls = 0;
    std::string error;
    QVERIFY(!Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error,
                                        failing(3, 1 << 30, &calls))); // a, b commit; c fails; both restores fail
    QVERIFY2(QString::fromStdString(error).contains("mixed: a.dat, b.dat"), error.c_str());
  }
  // A file that existed before is never deleted because its backup is missing: it is reported mixed instead.
  void missingBackupOfAnExistingFileIsNotTreatedAsNew() {
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    for (const char* name : {"a.dat", "b.dat"}) {
      write(staging.filePath(name), QByteArray("new ") + name);
      write(dest.filePath(name), QByteArray("old ") + name);
    }
    int calls = 0;
    const QString stagingPath = staging.path();
    const Module::CommitFile commit = [&calls, stagingPath](const QString& source, const QString& target) {
      if (++calls == 1) { // the backups vanish after the first replacement
        QDirIterator it(stagingPath, {"*.dat"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
          const QString path = it.next();
          if (QFileInfo(path).dir().path() != stagingPath) QFile::remove(path);
        }
      }
      return calls != 2 && copyOver(source, target);
    };
    std::string error;
    QVERIFY(!Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error, commit));
    QVERIFY2(QString::fromStdString(error).contains("mixed: a.dat"), error.c_str());
    QVERIFY(QFile::exists(dest.filePath("a.dat"))); // not deleted
  }
  // The backup copy of an overwritten file fails before anything is replaced (Windows lock, as in tst_project_edits).
  void backupFailureLeavesEveryFileUnchanged() {
#ifdef Q_OS_WIN
    QTemporaryDir staging, dest;
    QVERIFY(staging.isValid() && dest.isValid());
    for (const char* name : {"a.dat", "b.dat"}) {
      write(staging.filePath(name), QByteArray("new ") + name);
      write(dest.filePath(name), QByteArray("old ") + name);
    }
    const HANDLE lock = CreateFileW(reinterpret_cast<LPCWSTR>(dest.filePath("b.dat").utf16()), GENERIC_READ, 0,
                                    nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    QVERIFY(lock != INVALID_HANDLE_VALUE);
    std::string error;
    const bool published = Module::publishStagedFiles(staging.path().toStdString(), dest.path().toStdString(), error);
    CloseHandle(lock);
    QVERIFY(!published);
    QVERIFY2(QString::fromStdString(error).contains("unchanged"), error.c_str());
    QVERIFY(QDir(staging.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden).isEmpty());
    QCOMPARE(read(dest.filePath("a.dat")), QByteArray("old a.dat"));
    QCOMPARE(read(dest.filePath("b.dat")), QByteArray("old b.dat"));
#else
    QSKIP("Locking a destination file to fail its backup copy is Windows-only.");
#endif
  }
};

QTEST_GUILESS_MAIN(TstPublishSimulationInput)
#include "tst_publish_simulation_input.moc"

// TecplotLauncher owns the Tecplot path: it reads and writes the QSettings key and falls back to a registry lookup.
#include "TecplotLauncher.h"
#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class TestTecplotLauncher : public QObject {
  Q_OBJECT

  QTemporaryDir dir_;
  QString exe_;

  static QString key() { return QString(TecplotLauncher::kTecplotGroup) + '/' + TecplotLauncher::kTecplotExeKey; }
  static QVariant storedPath() { return QSettings().value(key()); }
  static void storePath(const QString& path) { QSettings().setValue(key(), path); }
  static void clearSettings() { QSettings().clear(); }

private slots:
  void initTestCase() {
    QCoreApplication::setOrganizationName("VSAFT3-tests");
    QCoreApplication::setApplicationName("tst_tecplot_launcher");
    QVERIFY(dir_.isValid());
    exe_ = dir_.filePath("tec360.exe");
    QFile f(exe_);
    QVERIFY(f.open(QIODevice::WriteOnly));
  }
  void init() { clearSettings(); }
  void cleanupTestCase() { clearSettings(); }

  void keepsStoredPathThatExists() {
    storePath(exe_);
    int lookups = 0;
    TecplotLauncher launcher([&] { ++lookups; return QString("elsewhere.exe"); });
    QCOMPARE(launcher.resolve(), exe_);
    QCOMPARE(lookups, 0);
  }

  void storesAndPersistsRegistryHit() {
    storePath("C:/missing/tec360.exe");
    TecplotLauncher launcher([this] { return exe_; });
    QCOMPARE(launcher.resolve(), exe_);
    QCOMPARE(launcher.path(), exe_);
    QCOMPARE(storedPath().toString(), exe_);
  }

  void missingPathWithoutRegistryHitIsEmpty() {
    TecplotLauncher launcher([] { return QString(); });
    QVERIFY(launcher.resolve().isEmpty());
    QVERIFY(!storedPath().isValid());
  }

  void setPathPersists() {
    TecplotLauncher launcher([] { return QString(); });
    launcher.setPath("  " + exe_ + " ");
    QCOMPARE(launcher.path(), exe_);
    QCOMPARE(storedPath().toString(), exe_);
  }

  // The window used to write the key on every close, so an unset path was saved as an empty value
  void closingWithoutPathWritesNothing() {
    { TecplotLauncher launcher([] { return QString(); }); }
    QVERIFY(!storedPath().isValid());
  }
};

QTEST_GUILESS_MAIN(TestTecplotLauncher)
#include "tst_tecplot_launcher.moc"

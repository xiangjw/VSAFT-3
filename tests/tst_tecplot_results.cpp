// Every Result menu entry names a macro that ships in GUI/macros and, where a writer is known, a data
// file that SLE3D writes. A rename on either side fails here instead of on screen.
#include <QtTest/QtTest>
#include "TecplotResults.h"

class TstTecplotResults : public QObject {
  Q_OBJECT
  static QByteArray solverSources() {
    QByteArray all;
    const QDir src(QStringLiteral(VSAFT_SOLVER_SRC_DIR));
    for (const auto& name : src.entryList({"*.f", "*.for", "*.f90"}, QDir::Files)) {
      QFile file(src.filePath(name));
      if (file.open(QIODevice::ReadOnly)) all += file.readAll().toLower();
    }
    return all;
  }
private slots:
  void macrosExist() {
    const QDir macros(QStringLiteral(VSAFT_MACRO_DIR));
    for (const auto& item : TecplotResults::kAll)
      QVERIFY2(macros.exists(item.macro), item.macro);
    for (const char* macro : TecplotResults::kPickedMacros)
      QVERIFY2(macros.exists(macro), macro);
  }
  void writtenFilesAreInSolverSource() {
    const QByteArray sources = solverSources();
    QVERIFY(!sources.isEmpty());
    for (const auto& item : TecplotResults::kAll) {
      if (!item.writerKnown) continue; // conductivity.dat and storage.dat: no SLE3D writer found yet
      QVERIFY2(sources.contains(QByteArray(item.dataFile).toLower()), item.dataFile);
    }
  }
  void dataPathJoinsOnce() {
    QCOMPARE(TecplotResults::dataPath("C:/run/", "O-mean.dat"), QDir::toNativeSeparators("C:/run/O-mean.dat"));
    QCOMPARE(TecplotResults::dataPath("C:/run", "O-mean.dat"), QDir::toNativeSeparators("C:/run/O-mean.dat"));
  }
};

QTEST_MAIN(TstTecplotResults)
#include "tst_tecplot_results.moc"

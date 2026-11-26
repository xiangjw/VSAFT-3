#include <QtTest/QtTest>
#include <QBuffer>
#include <QDataStream>
#include <QFile>
#include "ProjectManager.h"

// Phase 0.2: .vsp round trip of the project section.
//
// The file layout is the one MainWindow writes (GUI/src/MainWindow.cpp ~480):
//   quint32 magic "VSFT" | quint16 version (2) | quint64 viewStateOffset |
//   project body (ProjectManager::writeToStream) | view state at viewStateOffset
//
// The former ProjectManager::loadProject/saveProject (removed) did not use this
// layout (they skipped the offset), so they could not read the example files.
// This test goes through the
// stream functions and the same header MainWindow uses.
class TstVspRoundTrip : public QObject {
    Q_OBJECT

private:
    static constexpr int kHeaderBytes = 4 + 2 + 8;

    static QByteArray readAll(const QString& path) {
        QFile f(path);
        if (!f.open(QFile::ReadOnly)) return {};
        return f.readAll();
    }

    // Project body bytes: from after the header up to the view-state offset.
    static QByteArray projectBody(const QByteArray& file) {
        QDataStream ds(file);
        quint32 magic = 0;
        quint16 version = 0;
        quint64 viewStateOffset = 0;
        ds >> magic >> version >> viewStateOffset;
        if (magic != 0x56534654 || version < 2 || viewStateOffset < kHeaderBytes ||
            viewStateOffset > static_cast<quint64>(file.size()))
            return {};
        return file.mid(kHeaderBytes, static_cast<int>(viewStateOffset) - kHeaderBytes);
    }

private slots:
    void roundTrip_data() {
        QTest::addColumn<QString>("example");
        QTest::newRow("test1") << "test1.vsp";
        QTest::newRow("test2") << "test2.vsp";
    }

    void roundTrip() {
        QFETCH(QString, example);
        const QString src = QString::fromUtf8(VSAFT_EXAMPLES_DIR) + "/" + example;
        const QByteArray original = readAll(src);
        QVERIFY2(!original.isEmpty(), qPrintable("cannot read " + src));

        const QByteArray body = projectBody(original);
        QVERIFY2(!body.isEmpty(), "example has no valid VSFT v2 header");

        auto& pm = Module::ProjectManager::instance();

        // Read: body only, through readFromStream.
        QByteArray bodyIn = body;
        {
            QBuffer in(&bodyIn);
            in.open(QIODevice::ReadOnly);
            QDataStream ds(&in);
            QVERIFY2(pm.readFromStream(ds), "readFromStream failed on example body");
        }

        // Write: body through writeToStream.
        QByteArray written1;
        {
            QBuffer out(&written1);
            out.open(QIODevice::WriteOnly);
            QDataStream ds(&out);
            pm.writeToStream(ds);
        }
        // Same size as the original, but bytes differ: the cell->material map is
        // an unordered_map, so write order follows insertion order. Compare
        // content via a cycle instead.
        QCOMPARE(written1.size(), body.size());

        auto cycle = [&](const QByteArray& in) {
            QByteArray src = in, out;
            QBuffer rb(&src);
            rb.open(QIODevice::ReadOnly);
            QDataStream rd(&rb);
            [&] { QVERIFY2(pm.readFromStream(rd), "readFromStream failed"); }();
            QBuffer wb(&out);
            wb.open(QIODevice::WriteOnly);
            QDataStream wr(&wb);
            pm.writeToStream(wr);
            return out;
        };
        const QByteArray written2 = cycle(written1);
        const QByteArray written3 = cycle(written2);
        QCOMPARE(written2.size(), written1.size());
        // MSVC's unordered_map reverses order on each reload, so the stable
        // property is period 2: save N+2 == save N.
        QVERIFY2(written3 == written1, "save/load/save/load/save drifts");
    }
};

QTEST_APPLESS_MAIN(TstVspRoundTrip)
#include "tst_vsp_roundtrip.moc"

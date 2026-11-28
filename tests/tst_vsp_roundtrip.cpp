#include <QtTest/QtTest>
#include <QBuffer>
#include <QDataStream>
#include <QFile>
#include <QTemporaryDir>
#include "ProjectFile.h"
#include "ProjectManager.h"

// .vsp round trip of the project section, loaded through the production
// Module::loadProjectFile (magic, version, offsets, body read), no GUI.
//
// File layout: quint32 magic "VSFT" | quint16 version (2) | quint64 viewStateOffset |
//   project body (ProjectManager::writeToStream) | view block at viewStateOffset
class TstVspRoundTrip : public QObject {
    Q_OBJECT

private:
    using Err = Module::ProjectLoadError;
    static constexpr int kHeaderBytes = 4 + 2 + 8;

    static QByteArray readAll(const QString& path) {
        QFile f(path);
        if (!f.open(QFile::ReadOnly)) return {};
        return f.readAll();
    }

    static QString example(const QString& name) {
        return QString::fromUtf8(VSAFT_EXAMPLES_DIR) + "/" + name;
    }

    static QByteArray header(quint32 magic, quint16 version, quint64 offset) {
        QByteArray h;
        QDataStream ds(&h, QIODevice::WriteOnly);
        ds << magic << version << offset;
        return h;
    }

    // Writes bytes to a temp file and loads it.
    Module::ProjectLoadResult loadBytes(const QByteArray& bytes) {
        const QString path = dir_.filePath("case.vsp");
        QFile f(path);
        [&] { QVERIFY(f.open(QFile::WriteOnly | QFile::Truncate)); }();
        f.write(bytes);
        f.close();
        return Module::loadProjectFile(path);
    }

    QTemporaryDir dir_;

private slots:
    void roundTrip_data() {
        QTest::addColumn<QString>("example");
        QTest::newRow("test1") << "test1.vsp";
        QTest::newRow("test2") << "test2.vsp";
    }

    void roundTrip() {
        QFETCH(QString, example);
        const QString src = TstVspRoundTrip::example(example);
        const QByteArray original = readAll(src);
        QVERIFY2(!original.isEmpty(), qPrintable("cannot read " + src));

        auto& pm = Module::ProjectManager::instance();
        const auto loaded = Module::loadProjectFile(src);
        QCOMPARE(loaded.error, Err::None);
        QVERIFY2(!loaded.viewBlock.isEmpty(), "example has a view block");
        const qsizetype bodySize = original.size() - kHeaderBytes - loaded.viewBlock.size();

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
        QCOMPARE(written1.size(), bodySize);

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

    void errors() {
        const QByteArray good = readAll(example("test1.vsp"));
        QVERIFY(!good.isEmpty());
        quint64 off = 0;
        { QDataStream ds(good); quint32 m; quint16 v; ds >> m >> v >> off; }

        QCOMPARE(Module::loadProjectFile(dir_.filePath("missing.vsp")).error, Err::CannotOpen);
        QCOMPARE(loadBytes(QByteArray("VS")).error, Err::Truncated);

        QByteArray badMagic = good;
        badMagic[0] = 'X';
        QCOMPARE(loadBytes(badMagic).error, Err::BadMagic);

        QCOMPARE(loadBytes(header(0x56534654, 1, off) + good.mid(kHeaderBytes)).error, Err::OldVersion);

        QCOMPARE(loadBytes(header(0x56534654, 2, 5) + good.mid(kHeaderBytes)).error, Err::BadOffset);
        QCOMPARE(loadBytes(good.left(good.size() / 2)).error, Err::Truncated);

        // Body cut short but offset still inside the file: the body read must fail.
        QCOMPARE(loadBytes(header(0x56534654, 2, kHeaderBytes + 3) + good.mid(kHeaderBytes, 3)).error,
                 Err::BadBody);
    }

    void missingViewBlockFallsBack() {
        const QByteArray good = readAll(example("test1.vsp"));
        quint64 off = 0;
        { QDataStream ds(good); quint32 m; quint16 v; ds >> m >> v >> off; }
        const QByteArray body = good.mid(kHeaderBytes, static_cast<int>(off) - kHeaderBytes);

        // Offset 0 (no view saved) and offset at end of file both load, with an empty view block.
        for (quint64 o : {quint64(0), off}) {
            const auto r = loadBytes(header(0x56534654, 2, o) + body);
            QCOMPARE(r.error, Err::None);
            QVERIFY(r.viewBlock.isEmpty());
        }
    }
};

QTEST_APPLESS_MAIN(TstVspRoundTrip)
#include "tst_vsp_roundtrip.moc"

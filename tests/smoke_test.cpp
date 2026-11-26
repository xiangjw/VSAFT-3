#include <QtTest/QtTest>

// Phase 0.1: wiring check only. Real .vsp and solver tests come in 0.2 and 0.3.
class SmokeTest : public QObject {
    Q_OBJECT
private slots:
    void wiringWorks() { QVERIFY(true); }
};

QTEST_APPLESS_MAIN(SmokeTest)
#include "smoke_test.moc"

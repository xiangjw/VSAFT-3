#include <QtTest/QtTest>
#include <QApplication>
#include <QFile>
#include "ThemeLoader.h"

// The toolbar icon ink is chrome colour, so each theme's QSS supplies it (Theme::iconInk).
class TstThemeInk : public QObject {
  Q_OBJECT
  static void useTheme(const char* name) {
    QFile file(QString::fromUtf8(VSAFT_STYLES_DIR) + "/" + name + ".qss");
    QVERIFY2(file.open(QFile::ReadOnly | QFile::Text), name);
    qApp->setStyleSheet(QString::fromUtf8(file.readAll()));
  }
private slots:
  void defaultThemeHasDarkCheckedInk() {
    useTheme("default");
    QCOMPARE(Theme::iconInk(Theme::Ink::Checked), QColor("#163b7a"));
  }
  void darkThemeInk() {
    useTheme("dark");
    QCOMPARE(Theme::iconInk(Theme::Ink::Normal), QColor("#e6e6e6"));
    QCOMPARE(Theme::iconInk(Theme::Ink::Disabled), QColor("#6a6a6a"));
    QCOMPARE(Theme::iconInk(Theme::Ink::Checked), QColor("#17100a"));
  }
  void blueThemeInk() {
    useTheme("blue");
    QCOMPARE(Theme::iconInk(Theme::Ink::Normal), QColor("#e6e6e6"));
    QCOMPARE(Theme::iconInk(Theme::Ink::Disabled), QColor("#6a6a6a"));
    QCOMPARE(Theme::iconInk(Theme::Ink::Checked), QColor("#121c2b"));
  }
};

QTEST_MAIN(TstThemeInk)
#include "tst_theme_ink.moc"

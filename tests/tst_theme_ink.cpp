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
    QCOMPARE(Theme::iconInk(Theme::Ink::Checked), QColor("#1746a2"));
  }
  // DESIGN.md: draw from the palette; checked states are tinted, not filled.
  void defaultThemeStaysOnPalette() {
    QFile file(QString::fromUtf8(VSAFT_STYLES_DIR) + "/default.qss");
    QVERIFY(file.open(QFile::ReadOnly | QFile::Text));
    const QString qss = QString::fromUtf8(file.readAll()).toLower();
    for (const char* hex : {"#163b7a", "#2a7fff", "#0000ff", "#ff0000", "#f0f0f0", "#ccc;",
                            "#ddd", "#f9f9f9", "#dbe8ff", "#d1e2fc", "#dbe6fc", "#6b7686"})
      QVERIFY2(!qss.contains(hex), hex);
    QVERIFY(!qss.contains("indicator:checked { background: #2563eb"));
    // DESIGN.md "Visually rejected: gradients"; the checked radio must be a flat tint.
    QVERIFY2(!qss.contains("gradient"), "gradient fill in default theme");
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

#include <QtTest/QtTest>
#include <QDialog>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include "DialogSizing.h"

class TstDialogSizing : public QObject {
  Q_OBJECT
  static QSettings settings() { return QSettings(QCoreApplication::organizationName(), QCoreApplication::applicationName()); }

private slots:
  void initTestCase() {
    QCoreApplication::setOrganizationName("vsaft-dialog-sizing-test");
    QCoreApplication::setApplicationName("vsaft-dialog-sizing-test");
  }
  void init() { settings().remove("DialogSizes"); }
  void cleanupTestCase() { settings().remove("DialogSizes"); }

  void opensAtPreferredSizeWhenNothingSaved() {
    QDialog dialog;
    DialogSizing::rememberSize(&dialog, "Test", QSize(300, 200));
    QCOMPARE(dialog.size(), QSize(300, 200));
  }

  void clampsToNinetyPercentOfScreen() {
    const QRect area = QGuiApplication::primaryScreen()->availableGeometry();
    QDialog dialog;
    DialogSizing::rememberSize(&dialog, "Test", QSize(area.width() * 2, area.height() * 2));
    QCOMPARE(dialog.size(), QSize(area.width() * 9 / 10, area.height() * 9 / 10));
  }

  void restoresTheSizeSavedWhenTheDialogFinished() {
    {
      QDialog dialog;
      DialogSizing::rememberSize(&dialog, "Test", QSize(300, 200));
      dialog.resize(350, 250);
      dialog.done(QDialog::Rejected);
    }
    QDialog next;
    DialogSizing::rememberSize(&next, "Test", QSize(300, 200));
    QCOMPARE(next.size(), QSize(350, 250));
  }

  void keysAreIndependent() {
    {
      QDialog dialog;
      DialogSizing::rememberSize(&dialog, "A", QSize(300, 200));
      dialog.resize(350, 250);
      dialog.done(QDialog::Accepted);
    }
    QDialog other;
    DialogSizing::rememberSize(&other, "B", QSize(300, 200));
    QCOMPARE(other.size(), QSize(300, 200));
  }
};

QTEST_MAIN(TstDialogSizing)
#include "tst_dialog_sizing.moc"

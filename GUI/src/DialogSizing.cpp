#include "DialogSizing.h"

#include <QCoreApplication>
#include <QDialog>
#include <QGuiApplication>
#include <QRect>
#include <QScreen>
#include <QSettings>

namespace DialogSizing {

namespace {

QString settingsKey(const char* key) {
  return QStringLiteral("DialogSizes/") + QString::fromLatin1(key);
}

// At most 90% of the primary screen, so OK and Cancel stay visible on a small laptop.
QSize clampToScreen(const QSize size) {
  const QScreen* screen = QGuiApplication::primaryScreen();
  if (!screen) return size;
  const QRect area = screen->availableGeometry();
  return size.boundedTo(QSize(area.width() * 9 / 10, area.height() * 9 / 10));
}

}  // namespace

void rememberSize(QDialog* dialog, const char* key, const QSize preferred) {
  const QString name = settingsKey(key);
  const QSize saved = QSettings(QCoreApplication::organizationName(),
                                QCoreApplication::applicationName()).value(name).toSize();
  dialog->resize(clampToScreen(saved.isValid() ? saved : preferred));

  QObject::connect(dialog, &QDialog::finished, dialog, [dialog, name]() {
    QSettings(QCoreApplication::organizationName(), QCoreApplication::applicationName())
        .setValue(name, dialog->size());
  });
}

}  // namespace DialogSizing

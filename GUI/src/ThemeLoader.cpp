#include "ThemeLoader.h"
#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QStyle>
#include <QTextStream>
#include <QWidget>

namespace {

// Empty when the sheet is applied; otherwise the status message to show
QString loadStyleSheet(const QString& resourcePath, QWidget* parent) {
  QFile file(resourcePath);

  if (!file.exists()) {
    qApp->setStyleSheet("");
    return QString("Theme file not found: %1 - Using default theme").arg(resourcePath);
  }

  if (!file.open(QFile::ReadOnly | QFile::Text)) {
    QMessageBox::warning(parent, "Theme Error",
                         QString("Could not load theme file: %1\n%2").arg(resourcePath, file.errorString()));
    qApp->setStyleSheet("");
    return "Failed to load theme - using default";
  }

  QTextStream stream(&file);
  QString styleSheet = stream.readAll();
  file.close();

  qApp->setStyleSheet(styleSheet);

  if (qApp->style()) {
    qApp->style()->unpolish(qApp);
    qApp->style()->polish(qApp);
  }
  return {};
}

} // namespace

namespace Theme {

QString apply(const QString& themeName, QWidget* parent) {
  QString qssFile;
  if (themeName == "default") {
    qssFile = ":/styles/default.qss";
  } else if (themeName == "dark") {
    qssFile = ":/styles/dark.qss";
  } else if (themeName == "blue") {
    qssFile = ":/styles/blue.qss";
  }

  if (qssFile.isEmpty()) {
    return {};
  }
  return loadStyleSheet(qssFile, parent);
}

void setRole(QWidget* widget, const char* role) {
  widget->setProperty("role", role);
  if (widget->style()) {
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
  }
}

} // namespace Theme

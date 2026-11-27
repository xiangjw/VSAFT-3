#pragma once

#include <QString>

class QWidget;

/// Applies the built-in Qt style sheets (:/styles/*.qss) to the application.
namespace Theme {

/// Loads the style sheet for "default", "dark" or "blue". Unknown names change nothing.
/// Shows a warning dialog on read errors. Returns a status-bar message, or empty when there is none.
QString apply(const QString& themeName, QWidget* parent);

/// Marks a widget with a style role. The theme files (styles/*.qss) style it through
/// selectors such as QLabel[role="hint"]. Safe to call again when the role changes.
void setRole(QWidget* widget, const char* role);

} // namespace Theme

#pragma once

#include <QColor>
#include <QString>
#include <QTableWidget>

class QGroupBox;
class QFormLayout;
class QWidget;
class QColor;
class QIcon;
class QVBoxLayout;

/// Applies the built-in Qt style sheets (:/styles/*.qss) to the application.
namespace Theme {

/// Loads the style sheet for "default", "dark" or "blue". Unknown names change nothing.
/// Shows a warning dialog on read errors. Returns a status-bar message, or empty when there is none.
QString apply(const QString& themeName, QWidget* parent);

/// Marks a widget with a style role. The theme files (styles/*.qss) style it through
/// selectors such as QLabel[role="hint"]. Safe to call again when the role changes.
void setRole(QWidget* widget, const char* role);

/// Ink for toolbar icons, read from the current style sheet (QLabel[role="iconInk"], "iconInkDisabled", "iconInkChecked").
enum class Ink { Normal, Disabled, Checked };
QColor iconInk(Ink ink);

inline constexpr int colorSwatchSize = 16;
QIcon colorSwatch(const QColor& color);

class SidebarTable : public QTableWidget {
public:
  explicit SidebarTable(QWidget* parent, int swatchColumn = -1);
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;
};

/// Makes a group box collapse to its title when the title indicator is clicked.
/// Widgets hidden before the collapse stay hidden after expanding.
void makeCollapsible(QGroupBox* group, bool initiallyExpanded = true);

inline constexpr int sidebarSectionSpacing = 9;
inline constexpr int sidebarRowSpacing = 4;
inline constexpr int sidebarLabelWidth = 78;
inline constexpr int sidebarFieldSpacing = 8;
inline constexpr int sidebarInset = 5;
void alignSidebarForm(QFormLayout* form, int labelWidth = sidebarLabelWidth);
void addSidebarHeading(QVBoxLayout* layout, const QString& text);

} // namespace Theme

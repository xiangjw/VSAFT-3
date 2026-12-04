#pragma once

#include "TecplotResults.h"
#include <QString>
#include <functional>

class QWidget;

/// Opens solver output in Tecplot with a plot macro (the Result menu).
/// Tecplot runs in the application folder, where the .mcr macros live.
/// Owns the Tecplot executable path and its QSettings key; nothing else reads or writes them.
class TecplotLauncher {
public:
  static constexpr char kTecplotGroup[] = "TecPlot";
  static constexpr char kTecplotExeKey[] = "TecPlot Directory";

  /// Returns an existing executable or empty. Production looks at VSAFT2's Software\MMOC\TECPLOT,
  /// then Tecplot's own Software\Tecplot\Chorus\Tecplot360ExePath.
  using RegistryLookup = std::function<QString()>;

  /// Reads the stored path from QSettings.
  explicit TecplotLauncher(RegistryLookup lookup = findInRegistry);

  QString path() const { return exe_; }
  /// Help > Tecplot Directory: store and persist a user-chosen path.
  void setPath(const QString& path);

  /// The stored path if it exists, else the registry hit (stored and persisted), else empty. No UI.
  QString resolve();

  /// Each entry resolves the path first, or warns and does nothing.
  /// Ask for a data file, then open it with the macro.
  void plotPickedFile(QWidget* parent, const QString& title, const QString& macro);
  /// Ask for a simulation directory and open <dir>\<item.dataFile> with item.macro.
  void plotSimulationFile(QWidget* parent, const TecplotResults::Item& item);
  /// The hydraulic property plot: plotSimulationFile with TecplotResults::kPropertyField.
  void plotPropertyField(QWidget* parent) { plotSimulationFile(parent, TecplotResults::kPropertyField); }

  static QString findInRegistry();

private:
  bool ensureTecplot(QWidget* parent);

  RegistryLookup lookup_;
  QString exe_;
};

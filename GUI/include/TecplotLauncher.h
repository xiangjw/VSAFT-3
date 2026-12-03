#pragma once

#include "TecplotResults.h"
#include <QString>

class QWidget;

/// Opens solver output in Tecplot with a plot macro (the Result menu).
/// Tecplot runs in the application folder, where the .mcr macros live.
namespace TecplotLauncher {

inline constexpr char kTecplotGroup[] = "TecPlot";
inline constexpr char kTecplotExeKey[] = "TecPlot Directory";

/// Every function first checks tecplotExe exists; if not it looks in the registry (VSAFT2's Software\MMOC\TECPLOT, then
/// Tecplot's own Software\Tecplot\Chorus\Tecplot360ExePath), stores the hit in tecplotExe and QSettings, or warns and does nothing.

/// Ask for a data file, then open it with the macro. 
void plotPickedFile(QWidget* parent, QString& tecplotExe, const QString& title, const QString& macro);

/// Ask for a simulation directory
/// and open <dir>\<item.dataFile> with item.macro.
void plotSimulationFile(QWidget* parent, QString& tecplotExe, const TecplotResults::Item& item);

/// The hydraulic property plot: plotSimulationFile with TecplotResults::kPropertyField.
void plotPropertyField(QWidget* parent, QString& tecplotExe);

} // namespace TecplotLauncher

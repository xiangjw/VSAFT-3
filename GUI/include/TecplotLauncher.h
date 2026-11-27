#pragma once

#include <QString>

class QWidget;

/// Opens solver output in Tecplot with a plot macro (the Result menu).
/// Tecplot runs in the application folder, where the .mcr macros live.
namespace TecplotLauncher {

/// Ask for a data file, then open it with the macro. Does nothing when no Tecplot executable is set.
void plotPickedFile(QWidget* parent, const QString& tecplotExe, const QString& title, const QString& macro);

/// Warn when no Tecplot executable is set; otherwise ask for a simulation directory
/// and open <dir>\<dataFile> with the macro.
void plotSimulationFile(QWidget* parent, const QString& tecplotExe, const QString& dataFile, const QString& macro);

/// The hydraulic property plot. Like plotSimulationFile with property.dat and contour.mcr, but it passes
/// file and macro as one quoted argument, as the old code did.
void plotPropertyField(QWidget* parent, const QString& tecplotExe);

} // namespace TecplotLauncher

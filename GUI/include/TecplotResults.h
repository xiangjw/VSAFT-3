#pragma once

#include <QDir>
#include <QString>

/// What each Result menu entry opens in Tecplot. tst_tecplot_results checks every macro exists in GUI/macros and
/// every verified data file is written by SLE3D, so a rename on either side fails a test instead of on screen.
namespace TecplotResults {

struct Item {
  const char* dataFile; ///< file the solver writes into the simulation directory
  const char* macro;    ///< .mcr in GUI/macros, found in the application folder
  bool writerKnown;     ///< false: no SLE3D writer was found for dataFile (unverified)
};

inline constexpr Item kPropertyField{"O-material_tecplot.dat", "3D.mcr", true};
inline constexpr Item kConductivity{"conductivity.dat", "3D.mcr", false};
inline constexpr Item kStorage{"storage.dat", "3D.mcr", false};
inline constexpr Item kMean{"O-mean.dat", "mean.mcr", true};
inline constexpr Item kScatterHead{"O-scatterplot_head.dat", "scatterplot.mcr", true};
inline constexpr Item kScatterDrawdown{"O-scatterplot_drawdown.dat", "scatterplot.mcr", true};
inline constexpr Item kCriteria{"O-criteria.dat", "criteria.mcr", true};
inline constexpr Item kAll[] = {kPropertyField, kConductivity, kStorage, kMean, kScatterHead, kScatterDrawdown, kCriteria};

/// Entries where the user picks the data file use these macros; the test checks they exist too.
inline constexpr const char* kStateVariableMacro = "FwdObs-Stress#.mcr";
inline constexpr const char* kPickedMacros[] = {kStateVariableMacro, kPropertyField.macro, kScatterHead.macro};

inline QString dataPath(const QString& dir, const char* dataFile) {
  return QDir::toNativeSeparators(QDir(dir).filePath(QString::fromLatin1(dataFile)));
}

} // namespace TecplotResults

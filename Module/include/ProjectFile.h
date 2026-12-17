#pragma once

#include "ModuleExport.h"
#include <QByteArray>
#include <QString>
#include <vector>

namespace Module {

/// Why loadProjectFile failed. The GUI maps each value to its message box.
enum class ProjectLoadError {
  None,
  CannotOpen, ///< file missing or unreadable; ProjectLoadResult::detail has the OS reason
  BadMagic,   ///< not a VSAFT3 project file (including a file too short to hold the magic)
  OldVersion, ///< saved with a format older than kProjectVersion
  BadOffset,  ///< view-block offset points into the header
  Truncated,  ///< valid magic, but shorter than the header or than its recorded view-block offset
  BadBody,    ///< decodeProject rejected the project body
  NoStresses  ///< the body decoded, but holds no stress; a project must have one to run
};

struct WellSeriesRepair {
  // QString shares repeated labels. Format the combined text only when displaying this repair.
  int wellId;
  int stressId;
  QString well;
  QString stress;
  QString detail;

  QString text() const {
    return QStringLiteral("Well '%1' (ID %2) in stress '%3' (ID %4): %5")
        .arg(well, QString::number(wellId), stress, QString::number(stressId), detail);
  }
};

struct ProjectLoadResult {
  ProjectLoadError error = ProjectLoadError::None;
  QString detail;       ///< OS error text for CannotOpen; a reason for some view-block errors
  std::vector<WellSeriesRepair> repairs; ///< a repaired project opens marked changed
  QByteArray viewBlock; ///< raw bytes after the project body; empty when the file has none. The GUI parses them.
  bool ok() const { return error == ProjectLoadError::None; }
};

// .vsp layout: quint32 magic "VSFT" | quint16 version | quint64 viewBlockOffset |
//              project body (encodeProject) | view block at viewBlockOffset
//              The body may end with initial conditions ("ICND"), random fields ("RFLD"),
//              sparse cell properties ("CELL"), and hard data ("HARD"). Older applications may reject these sections.
//              A view offset that lands on a body-section tag is damaged: BadBody.
// kProjectVersion is the oldest version loadProjectFile accepts and the one a save writes.
constexpr quint32 kProjectMagic = 0x56534654;
constexpr quint16 kProjectVersion = 2;
constexpr int kProjectHeaderBytes = 4 + 2 + 8;

/// Why saveProjectFile failed. The previous file at the path is left untouched in every case.
enum class ProjectSaveError {
  None,
  CannotOpen,  ///< temp file next to the target cannot be created; ProjectSaveResult::detail has the OS reason
  WriteFailed, ///< the project body did not serialize, or the temp file took fewer bytes than offered
  CommitFailed, ///< renaming the temp file over the target failed
  BadViewBlock ///< the view block exceeds 16 MiB or starts with a reserved project section tag
};

struct ProjectSaveResult {
  ProjectSaveError error = ProjectSaveError::None;
  QString detail; ///< OS error text
  bool ok() const { return error == ProjectSaveError::None; }
};

/// Reads a project file into ProjectManager::instance(). Offset 0 means "no view block"; view blocks are limited to 16 MiB.
MODULE_API ProjectLoadResult loadProjectFile(const QString& path);

/// Writes ProjectManager::instance() plus viewBlock (empty = none, offset 0) to path
/// through a temp file renamed into place, so a failed save never damages an existing file.
MODULE_API ProjectSaveResult saveProjectFile(const QString& path, const QByteArray& viewBlock);

} // namespace Module

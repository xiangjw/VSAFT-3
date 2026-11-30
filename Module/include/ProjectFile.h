#pragma once

#include "ModuleExport.h"
#include <QByteArray>
#include <QString>

namespace Module {

/// Why loadProjectFile failed. The GUI maps each value to its message box.
enum class ProjectLoadError {
  None,
  CannotOpen, ///< file missing or unreadable; ProjectLoadResult::detail has the OS reason
  BadMagic,   ///< not a VSAFT3 project file (including a file too short to hold the magic)
  OldVersion, ///< saved with a format older than kProjectVersion
  BadOffset,  ///< view-block offset points into the header
  Truncated,  ///< valid magic, but shorter than the header or than its recorded view-block offset
  BadBody     ///< ProjectManager::readFromStream rejected the project body
};

struct ProjectLoadResult {
  ProjectLoadError error = ProjectLoadError::None;
  QString detail;       ///< OS error text for CannotOpen
  QByteArray viewBlock; ///< raw bytes after the project body; empty when the file has none. The GUI parses them.
  bool ok() const { return error == ProjectLoadError::None; }
};

// .vsp layout: quint32 magic "VSFT" | quint16 version | quint64 viewBlockOffset |
//              project body (ProjectManager::writeToStream) | view block at viewBlockOffset
//              The body may end with initial conditions ("ICND"), random fields ("RFLD"),
//              and sparse cell properties ("CELL"). Older application versions may reject these sections.
//              A view offset that lands on a body-section tag is damaged: BadBody.
// kProjectVersion is the oldest version loadProjectFile accepts and the one a save writes.
constexpr quint32 kProjectMagic = 0x56534654;
constexpr quint16 kProjectVersion = 2;
constexpr int kProjectHeaderBytes = 4 + 2 + 8;
constexpr quint32 kInitialConditionTag = 0x49434E44; // "ICND", first thing of the initial-conditions section
constexpr quint32 kCellPropertiesTag = 0x43454C4C;
constexpr quint32 kRandomFieldsTag = 0x52464C44;
constexpr quint32 kHardDataTag = 0x48415244;

/// Why saveProjectFile failed. The previous file at the path is left untouched in every case.
enum class ProjectSaveError {
  None,
  CannotOpen,  ///< temp file next to the target cannot be created; ProjectSaveResult::detail has the OS reason
  WriteFailed, ///< the project body did not serialize, or the temp file took fewer bytes than offered
  CommitFailed, ///< renaming the temp file over the target failed
  BadViewBlock ///< the view block exceeds 16 MiB or starts with the reserved initial-conditions tag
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

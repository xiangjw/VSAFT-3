#pragma once

#include "ModuleExport.h"
#include <QByteArray>
#include <QString>

namespace Module {

/// Why loadProjectFile failed. The GUI maps each value to its message box.
enum class ProjectLoadError {
  None,
  CannotOpen, ///< file missing or unreadable; ProjectLoadResult::detail has the OS reason
  BadMagic,   ///< not a VSAFT3 project file
  OldVersion, ///< saved with a format older than kProjectVersion
  BadOffset,  ///< view-block offset points into the header
  Truncated,  ///< file shorter than the header or than its recorded view-block offset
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
// kProjectVersion is the oldest version loadProjectFile accepts and the one a save writes.
constexpr quint32 kProjectMagic = 0x56534654;
constexpr quint16 kProjectVersion = 2;
constexpr int kProjectHeaderBytes = 4 + 2 + 8;

/// Reads a project file into ProjectManager::instance(). Offset 0 means "no view block".
MODULE_API ProjectLoadResult loadProjectFile(const QString& path);

} // namespace Module

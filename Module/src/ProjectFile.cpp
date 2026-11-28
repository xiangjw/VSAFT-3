#include "ProjectFile.h"
#include "ProjectManager.h"
#include <QDataStream>
#include <QFile>

namespace Module {

ProjectLoadResult loadProjectFile(const QString& path) {
  ProjectLoadResult r;
  QFile file(path);
  if (!file.open(QFile::ReadOnly)) {
    r.error = ProjectLoadError::CannotOpen;
    r.detail = file.errorString();
    return r;
  }
  const QByteArray bytes = file.readAll();

  QDataStream ds(bytes);
  quint32 magic = 0;
  ds >> magic;
  if (ds.status() == QDataStream::ReadPastEnd) {
    r.error = ProjectLoadError::Truncated;
    return r;
  }
  if (magic != kProjectMagic) {
    r.error = ProjectLoadError::BadMagic;
    return r;
  }
  quint16 version = 0;
  ds >> version;
  if (ds.status() == QDataStream::Ok && version < kProjectVersion) {
    r.error = ProjectLoadError::OldVersion;
    return r;
  }
  quint64 viewOffset = 0;
  ds >> viewOffset;
  if (ds.status() != QDataStream::Ok) {
    r.error = ProjectLoadError::Truncated;
    return r;
  }
  const bool hasView = viewOffset != 0;
  if (hasView && viewOffset < kProjectHeaderBytes) {
    r.error = ProjectLoadError::BadOffset;
    return r;
  }
  if (hasView && viewOffset > static_cast<quint64>(bytes.size())) {
    r.error = ProjectLoadError::Truncated;
    return r;
  }

  const qsizetype bodyEnd = hasView ? static_cast<qsizetype>(viewOffset) : bytes.size();
  const QByteArray body = bytes.mid(kProjectHeaderBytes, bodyEnd - kProjectHeaderBytes);
  QDataStream bodyStream(body);
  if (!ProjectManager::instance().readFromStream(bodyStream) ||
      bodyStream.status() != QDataStream::Ok) {
    r.error = ProjectLoadError::BadBody;
    return r;
  }
  if (hasView) r.viewBlock = bytes.mid(static_cast<qsizetype>(viewOffset));
  return r;
}

} // namespace Module

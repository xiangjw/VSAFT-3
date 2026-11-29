#include "ProjectFile.h"
#include "ProjectManager.h"
#include <QDataStream>
#include <QFile>
#include <QSaveFile>

namespace Module {

ProjectLoadResult loadProjectFile(const QString& path) {
  ProjectLoadResult r;
  QFile file(path);
  if (!file.open(QFile::ReadOnly)) {
    r.error = ProjectLoadError::CannotOpen;
    r.detail = file.errorString();
    return r;
  }
  // Not a project file: refuse on the first four bytes without buffering the rest.
  QDataStream first(file.peek(4));
  quint32 firstMagic = 0;
  first >> firstMagic;
  if (first.status() != QDataStream::Ok || firstMagic != kProjectMagic) {
    r.error = ProjectLoadError::BadMagic;
    return r;
  }
  const QByteArray bytes = file.readAll();

  QDataStream ds(bytes);
  quint32 magic = 0;
  ds >> magic;
  if (ds.status() == QDataStream::ReadPastEnd) {
    r.error = ProjectLoadError::BadMagic; // too short to even hold the magic: not a project file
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

  if (hasView) {
    // Only the initial-conditions section can follow the settings inside the body, and a view block never starts with
    // its tag: an offset on it would end the body early (default initial conditions) and misread the section as a view.
    QDataStream atOffset(bytes.mid(static_cast<qsizetype>(viewOffset), 4));
    quint32 tag = 0;
    atOffset >> tag;
    if (atOffset.status() == QDataStream::Ok && tag == kInitialConditionTag) {
      r.error = ProjectLoadError::BadBody;
      return r;
    }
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

ProjectSaveResult saveProjectFile(const QString& path, const QByteArray& viewBlock) {
  ProjectSaveResult r;

  // The reader rejects a view block that starts with the ICND tag: refuse before touching the target.
  if (viewBlock.startsWith(QByteArray("ICND"))) {
    r.error = ProjectSaveError::BadViewBlock;
    r.detail = QStringLiteral("view block starts with the reserved initial-conditions tag");
    return r;
  }

  QByteArray body;
  QDataStream bodyStream(&body, QIODevice::WriteOnly);
  ProjectManager::instance().writeToStream(bodyStream);
  if (bodyStream.status() != QDataStream::Ok) {
    r.error = ProjectSaveError::WriteFailed;
    const auto& ic = ProjectManager::instance().initialConditionData();
    r.detail = ic.isValid() ? QStringLiteral("project data could not be serialized")
                            : QString::fromStdString("invalid initial conditions: " + ic.validationMessage());
    return r;
  }

  const quint64 viewOffset = viewBlock.isEmpty() ? 0 : kProjectHeaderBytes + static_cast<quint64>(body.size());
  QByteArray bytes;
  QDataStream ds(&bytes, QIODevice::WriteOnly);
  ds << kProjectMagic << kProjectVersion << viewOffset;
  bytes += body;
  bytes += viewBlock;

  QSaveFile file(path);
  if (!file.open(QFile::WriteOnly)) {
    r.error = ProjectSaveError::CannotOpen;
    r.detail = file.errorString();
    return r;
  }
  if (file.write(bytes) != bytes.size()) {
    r.error = ProjectSaveError::WriteFailed;
    r.detail = file.errorString();
    file.cancelWriting();
    return r;
  }
  if (!file.commit()) {
    r.error = ProjectSaveError::CommitFailed;
    r.detail = file.errorString();
    return r;
  }
  ProjectManager::instance().markClean();
  return r;
}

} // namespace Module

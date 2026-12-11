#include "ProjectFile.h"
#include "ProjectCodec.h"
#include "ProjectManager.h"
#include "ProjectSection.h"
#include "GridData.h"
#include <QDataStream>
#include <QFile>
#include <QSaveFile>

namespace Module {

namespace {
constexpr qint64 kMaxViewBlockBytes = 16 * 1024 * 1024;

bool startsWithBodyTag(const QByteArray& data) {
  QDataStream stream(data);
  return readProjectSection(stream).has_value();
}

class ProjectBodyDevice : public QIODevice {
public:
  ProjectBodyDevice(QFile& file, qint64 start, qint64 length)
      : file_(file), start_(start), length_(length) {
    open(QIODevice::ReadOnly | QIODevice::Unbuffered);
  }

  qint64 size() const override { return length_; }
  qint64 bytesAvailable() const override { return length_ - pos() + QIODevice::bytesAvailable(); }
  bool isSequential() const override { return false; }

protected:
  qint64 readData(char* data, qint64 maxSize) override {
    if (!file_.seek(start_ + pos())) return -1;
    return file_.read(data, qMin(maxSize, length_ - pos()));
  }
  qint64 writeData(const char*, qint64) override { return -1; }

private:
  QFile& file_;
  qint64 start_;
  qint64 length_;
};
}

ProjectLoadResult loadProjectFile(const QString& path) {
  ProjectLoadResult r;
  QFile file(path);
  if (!file.open(QFile::ReadOnly)) {
    r.error = ProjectLoadError::CannotOpen;
    r.detail = file.errorString();
    return r;
  }
  QDataStream ds(&file);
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
  if (hasView && viewOffset > static_cast<quint64>(file.size())) {
    r.error = ProjectLoadError::Truncated;
    return r;
  }

  if (hasView) {
    const qint64 viewSize = file.size() - static_cast<qint64>(viewOffset);
    if (viewSize > kMaxViewBlockBytes || !file.seek(static_cast<qint64>(viewOffset))) {
      r.error = ProjectLoadError::BadBody;
      return r;
    }
    r.viewBlock = file.read(viewSize);
    if (r.viewBlock.size() != viewSize) {
      r.error = ProjectLoadError::Truncated;
      r.viewBlock.clear();
      return r;
    }
    // A view cannot start with a body-section tag: that would hide a section at the recorded offset.
    if (startsWithBodyTag(r.viewBlock)) {
      r.error = ProjectLoadError::BadBody;
      r.viewBlock.clear();
      return r;
    }
  }

  const qint64 bodyEnd = hasView ? static_cast<qint64>(viewOffset) : file.size();
  ProjectBodyDevice body(file, kProjectHeaderBytes, bodyEnd - kProjectHeaderBytes);
  QDataStream bodyStream(&body);
  std::string whyNot;
  auto contents = decodeProject(bodyStream, &whyNot);
  if (!contents || bodyStream.status() != QDataStream::Ok) {
    r.error = ProjectLoadError::BadBody;
    r.detail = QString::fromStdString(whyNot);
    r.viewBlock.clear();
    return r;
  }
  for (const auto& n : contents->notices) {
    if (!r.notice.isEmpty()) r.notice += '\n';
    r.notice += QString::fromStdString(n);
  }
  ProjectManager::instance().replaceContents(*contents);
  // The file on disk still holds the dropped data, so the open project counts as changed until it is saved.
  if (!r.notice.isEmpty()) ProjectManager::instance().markDirty();
  return r;
}

ProjectSaveResult saveProjectFile(const QString& path, const QByteArray& viewBlock) {
  ProjectSaveResult r;

  // Body-section tags cannot start a view block.
  if (viewBlock.size() > kMaxViewBlockBytes || startsWithBodyTag(viewBlock)) {
    r.error = ProjectSaveError::BadViewBlock;
    r.detail = viewBlock.size() > kMaxViewBlockBytes
                   ? QStringLiteral("view block exceeds the 16 MiB limit")
                   : QStringLiteral("view block starts with a reserved project-body tag");
    return r;
  }

  QSaveFile file(path);
  if (!file.open(QFile::WriteOnly)) {
    r.error = ProjectSaveError::CannotOpen;
    r.detail = file.errorString();
    return r;
  }

  QDataStream ds(&file);
  ds << kProjectMagic << kProjectVersion << quint64(0);
  std::string whyNot;
  encodeProject(ds, ProjectManager::instance(), &whyNot);
  if (ds.status() != QDataStream::Ok) {
    r.error = ProjectSaveError::WriteFailed;
    file.cancelWriting();
    if (!whyNot.empty()) {
      r.detail = QString::fromStdString(whyNot);
      return r;
    }
    const auto& ic = ProjectManager::instance().initialConditionData();
    r.detail = ic.isValid() ? QStringLiteral("project data could not be serialized")
                            : QString::fromStdString("invalid initial conditions: " + ic.validationMessage());
    const auto& grid = ProjectManager::instance().gridData();
    const long nodeCount = grid.isInitialized() ? grid.totalRefinedNodes() : 0;
    for (const long nodeId : ic.nodesWithOverrides()) {
      if (nodeId < 0 || nodeId >= nodeCount) {
        r.detail = QStringLiteral("initial-condition override references node %1 outside the current grid").arg(nodeId);
        break;
      }
    }
    return r;
  }

  const quint64 viewOffset = viewBlock.isEmpty() ? 0 : static_cast<quint64>(file.pos());
  if (file.write(viewBlock) != viewBlock.size() ||
      !file.seek(sizeof(quint32) + sizeof(quint16))) {
    r.error = ProjectSaveError::WriteFailed;
    r.detail = file.errorString();
    file.cancelWriting();
    return r;
  }
  ds << viewOffset;
  if (ds.status() != QDataStream::Ok) {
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

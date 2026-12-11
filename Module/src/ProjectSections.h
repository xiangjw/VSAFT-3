#pragma once

#include <QByteArray>
#include <QDataStream>
#include <optional>

namespace Module {

class ProjectManager;
struct ProjectContents;

// The optional sections of a project body, one encode and one decode each, side by side in ProjectSections.cpp.
// ProjectCodec.cpp owns the order and the "write the anchor section if any later one is written" rule.
namespace Sections {

// Encode: nullopt when the project's data for the section is invalid, an empty array when the section is not
// needed, otherwise the tagged bytes. `like` supplies the stream settings.
// InitialConditions is also written when `forced`: a later section is present and needs it as its anchor.
std::optional<QByteArray> encodeInitialConditions(const QDataStream& like, const ProjectManager& pm, bool forced);
std::optional<QByteArray> encodeRandomFields(const QDataStream& like, const ProjectManager& pm);
std::optional<QByteArray> encodeCellProperties(const QDataStream& like, const ProjectManager& pm);
std::optional<QByteArray> encodeHardData(const QDataStream& like, const ProjectManager& pm);
std::optional<QByteArray> encodeInverseControl(const QDataStream& like, const ProjectManager& pm);
std::optional<QByteArray> encodeOutputControl(const QDataStream& like, const ProjectManager& pm);

// Decode: read the section after its tag has been consumed, validate it and apply it to `c`. False when bad.
// decodeInitialConditions is the exception: it reads its own tag, and accepts a body that ends here (an older
// file), which keeps the default initial conditions.
bool decodeInitialConditions(QDataStream& ds, ProjectContents& c, qint64 savedNodes);
bool decodeRandomFields(QDataStream& ds, ProjectContents& c);
bool decodeCellProperties(QDataStream& ds, ProjectContents& c);
bool decodeHardData(QDataStream& ds, ProjectContents& c);
bool decodeInverseControl(QDataStream& ds, ProjectContents& c);
bool decodeOutputControl(QDataStream& ds, ProjectContents& c);

} // namespace Sections
} // namespace Module

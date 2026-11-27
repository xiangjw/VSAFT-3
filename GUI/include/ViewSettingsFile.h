#pragma once

#include "ProjectViewState.h"

class QDataStream;

/// The .vvw view settings file (View > Save/Load View). Same fields as the view block in a .vsp,
/// with its own header ("VVIW", version 1) and no offset.
namespace ViewSettingsFile {

/// Writes the header and the view settings.
void write(QDataStream& out, const ProjectViewState& state);

/// Reads a .vvw file into state. Returns false when the header is not a view settings file.
bool read(QDataStream& in, ProjectViewState& state);

} // namespace ViewSettingsFile

#pragma once
#include "ModuleExport.h"
#include <QStringList>

namespace Module {

// The files in `folder` that a run there replaces: vsaft3.con and the solver outputs it names.
MODULE_API QStringList filesARunReplaces(const QString& folder);

} // namespace Module

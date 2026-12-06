#pragma once
#include "ModuleExport.h"
#include <QString>
#include <vector>

namespace Module {

// An output-times file: a count on the first line, then one time per line. Lines after the counted times are
// ignored. Only the format is checked here; ProjectManager::replaceOutputTimes checks the range.
struct OutputTimesFile {
  std::vector<double> times;
  QString error; // empty when the file parsed
};

MODULE_API OutputTimesFile parseOutputTimes(const QString& text);

} // namespace Module

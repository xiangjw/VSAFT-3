#include "OutputTimesFile.h"
#include <QTextStream>

namespace Module {

OutputTimesFile parseOutputTimes(const QString& text) {
  QString source = text;
  QTextStream in(&source);
  bool ok = false;
  const int count = in.readLine().trimmed().toInt(&ok);
  if (!ok || count < 0) return {{}, QStringLiteral("Invalid number of times.")};
  OutputTimesFile result;
  for (int item = 1; item <= count; ++item) {
    const QString line = in.readLine().trimmed();
    if (line.isEmpty()) return {{}, QStringLiteral("Missing data for item %1.").arg(item)};
    const double value = line.toDouble(&ok);
    if (!ok) return {{}, QStringLiteral("Invalid float value for item %1.").arg(item)};
    result.times.push_back(value);
  }
  return result;
}

} // namespace Module

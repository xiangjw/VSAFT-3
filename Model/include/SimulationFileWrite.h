#pragma once

#include <QFile>
#include <QTextStream>
#include <string>

// Opens `file` for writing text. `name` is the bare solver file name used in the error ("Cannot create element.dat").
inline bool openSimulationFile(QFile& file, const std::string& name, std::string& errorMessage) {
  if (file.open(QIODevice::WriteOnly | QIODevice::Text))
    return true;
  errorMessage = "Cannot create " + name;
  return false;
}

inline bool finishSimulationFile(QTextStream& stream, QFile& file, std::string& errorMessage) {
  stream.flush();
  const bool flushed = stream.status() == QTextStream::Ok && file.flush();
  file.close();
  if (!flushed || file.error() != QFileDevice::NoError) {
    errorMessage = "Cannot finish writing " + file.fileName().toStdString();
    return false;
  }
  return true;
}

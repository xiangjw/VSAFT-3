#pragma once

#include <QFile>
#include <QTextStream>
#include <string>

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

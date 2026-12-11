#pragma once

#include <QDataStream>
#include <optional>

namespace Module {

enum class ProjectSection : quint32 {
  InitialConditions = 0x49434E44,
  RandomFields = 0x52464C44,
  CellProperties = 0x43454C4C,
  HardData = 0x48415244,
  InverseControl = 0x494E5643,
  OutputControl = 0x4F555450,
};

inline std::optional<ProjectSection> readProjectSection(QDataStream& stream) {
  if (stream.atEnd() || stream.status() != QDataStream::Ok) return std::nullopt;

  ProjectSection section{};
  stream >> section;
  if (stream.status() != QDataStream::Ok) return std::nullopt;

  switch (section) {
  case ProjectSection::InitialConditions:
  case ProjectSection::RandomFields:
  case ProjectSection::CellProperties:
  case ProjectSection::HardData:
  case ProjectSection::InverseControl:
  case ProjectSection::OutputControl:
    return section;
  }
  stream.setStatus(QDataStream::ReadCorruptData);
  return std::nullopt;
}

}

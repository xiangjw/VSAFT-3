#pragma once

#include <sstream>
#include <string>
#include <vector>

namespace Model::Csv {

/** Strips a leading UTF-8 BOM, e.g. from Excel. */
inline void stripBom(std::string& line) {
  if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
}

inline std::string trimmed(const std::string& text) {
  const auto first = text.find_first_not_of(" \t\r");
  if (first == std::string::npos) return {};
  return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

/** Splits on commas and trims each field. No quoting. */
inline std::vector<std::string> splitLine(const std::string& line) {
  std::vector<std::string> fields;
  std::istringstream stream(line);
  for (std::string field; std::getline(stream, field, ',');) fields.push_back(trimmed(field));
  return fields;
}

/** True only when the whole text is one number; trailing characters make it fail. */
inline bool parseNumber(const std::string& text, double& value) {
  try {
    size_t used = 0;
    value = std::stod(text, &used);
    return used == text.size();
  } catch (const std::exception&) {
    return false;
  }
}

}  // namespace Model::Csv

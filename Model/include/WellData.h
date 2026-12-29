#pragma once

#include "ModelExport.h"
#include "WellDefinition.h"
#include <vector>
#include <string>
#include <QObject>

class QFile;

namespace Model {

/**
 * @brief Manages all well definitions in the project
 * 
 * Stores only physical well locations (x, y, z, name).
 * Well assignments (pumping/monitoring with time series data) are handled 
 * per stress period in Stress class via WellStressAssignment.
 */
class MODEL_EXPORT WellData : public QObject {
  Q_OBJECT

public:
  void swapData(WellData& other) noexcept {
    wells_.swap(other.wells_);
    std::swap(nextId_, other.nextId_);
  }
  // Takes the wells and ids of `other` (which gets the old ones) and emits wellsChanged once.
  void takeWellsFrom(WellData& other);
  WellData();
  ~WellData() override = default;

  // Well management
  int addWell(const WellDefinition& well);
  void updateWell(int wellId, const WellDefinition& well);
  void removeWell(int wellId);
  void clear();
  bool exportToFile(const std::string& filepath, std::string& errorMessage) const;
  // Writes wells.dat to `file`, which must be closed (it is opened here); the seam that lets a test inject a write failure.
  bool exportToFile(QFile& file, std::string& errorMessage) const;
  // Access
  WellDefinition* getWell(int wellId);
  const WellDefinition* getWell(int wellId) const;
  const std::vector<WellDefinition>& getAllWells() const { return wells_; }
  int wellCount() const { return static_cast<int>(wells_.size()); }

  // Search
  int findWellByName(const std::string& name) const;
  std::vector<int> findWellsNear(double x, double y, double radius) const;
  int findClosestWell(double x, double y) const;

  // For deserialization: add well with its existing ID preserved
  void directAddWell(const WellDefinition& well);
  // Replaces every well, keeping their ids, and emits wellsChanged (undo and redo of well edits). Ids are not reused.
  void setWells(std::vector<WellDefinition> wells);

  // Import/Export
  // Fills an empty WellData; a failed import leaves it partly filled, so import into a temporary.
  bool importFromCSV(const std::string& filename, std::string& errorMessage);
  bool exportToCSV(const std::string& filename, std::string& errorMessage) const;
signals:
  /**
   * @brief Emitted when well definitions change (add/remove/update/import/clear)
   * Triggers: Well panel table refresh, well visualization update, well legend update
   */
  void wellsChanged();

private:
  std::vector<WellDefinition> wells_;
  int nextId_{1};

  int findWellIndex(int wellId) const;
  static double distanceSquared(double x1, double y1, double x2, double y2);
};

} // namespace Model

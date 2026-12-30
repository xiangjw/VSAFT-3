#pragma once

#include <QWidget>
#include "Types.h"

class QLabel;

class InfoPanel : public QWidget {
  Q_OBJECT

public:
  explicit InfoPanel(QWidget* parent = nullptr);
  ~InfoPanel() override = default;

  void setInfo(const QString& html) const;
  void clearInfo() const;
  /// The idle text names what hovering reveals: nodes while node picking, cells otherwise.
  void setPickTarget(SelectionMode target) const;

  /// Hover/pick text. title is "Cell ID" or "Selected Cell ID". propertyName empty = no property line.
  void showCellInfo(const QString& title, long cellId, double x, double y, double z, const QString& material,
                    const QString& propertyName = {}, double propertyValue = 0.0) const;
  void showNodeInfo(long long nodeId, const QString& bcType, double x, double y, double z) const;
  void showWellInfo(const QString& name, const QString& type, double x, double y, double z) const;

private:
  QLabel* label_{nullptr};
  mutable SelectionMode target_{SelectionMode::Cell};
  mutable bool idle_{true};
};

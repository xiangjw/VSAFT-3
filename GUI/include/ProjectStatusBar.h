#pragma once

#include <QStatusBar>

class ProjectStatusBar : public QStatusBar {
public:
  explicit ProjectStatusBar(QWidget* parent = nullptr);
  void showNodeSelection(long long nodeId, bool selected);
};

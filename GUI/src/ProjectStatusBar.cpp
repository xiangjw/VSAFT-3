#include "ProjectStatusBar.h"

ProjectStatusBar::ProjectStatusBar(QWidget* parent) : QStatusBar(parent) {
  connect(this, &QStatusBar::messageChanged, this, [this](const QString& message) {
    if (message.isEmpty()) showMessage("Ready");
  });
  showMessage("Ready");
}

void ProjectStatusBar::showNodeSelection(const long long nodeId, const bool selected) {
  showMessage(QString("Node %1 %2").arg(nodeId).arg(selected ? "selected" : "deselected"), 2000);
}

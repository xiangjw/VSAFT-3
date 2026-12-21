#pragma once

#include <QObject>
#include "ProjectManager.h"

class ProjectRefreshNotifier : public QObject {
  Q_OBJECT

public:
  explicit ProjectRefreshNotifier(QObject* parent = nullptr) : QObject(parent) {}

  void notifyProjectReplaced() { emit projectReplaced(); }

signals:
  void projectReplaced();
};

template <typename Receiver, typename Slot>
void connectProjectRefresh(ProjectRefreshNotifier* notifier, Receiver* receiver, Slot slot) {
  if (notifier) {
    QObject::connect(notifier, &ProjectRefreshNotifier::projectReplaced, receiver, slot);
  } else {
    QObject::connect(&Module::ProjectManager::instance(), &Module::ProjectManager::projectReplaced, receiver, slot);
  }
}

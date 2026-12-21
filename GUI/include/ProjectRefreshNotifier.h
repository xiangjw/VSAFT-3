#pragma once

#include <QObject>

class ProjectRefreshNotifier : public QObject {
  Q_OBJECT

public:
  explicit ProjectRefreshNotifier(QObject* parent = nullptr) : QObject(parent) {}

  void notify() { emit ready(); }

signals:
  void ready();
};

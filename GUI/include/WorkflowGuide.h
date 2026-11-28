#pragma once

#include <QWidget>
#include <array>

class QPushButton;
class QTabWidget;

/// Progress above the left tabs: Grid, Materials, BCs, Wells, Run. Each chip shows whether the
/// step has data and jumps to the tab that edits it; "Next" jumps to the first open step.
/// Read-only on the project. Call refresh() whenever project data may have changed.
class WorkflowGuide : public QWidget {
public:
  explicit WorkflowGuide(QTabWidget* tabs, QWidget* parent = nullptr);
  void refresh();
  /// Whether the last simulation run succeeded; the owner clears it when the project changes.
  void setRunSucceeded(bool succeeded);

private:
  static constexpr int StepCount = 5;
  QTabWidget* tabs_;
  std::array<QPushButton*, StepCount> chips_{};
  QPushButton* next_{nullptr};
  int nextStep_{0};
  bool runSucceeded_{false};
};

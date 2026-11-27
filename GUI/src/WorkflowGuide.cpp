#include "WorkflowGuide.h"
#include "ProjectManager.h"
#include "BoundaryConditionData.h"
#include "GridData.h"
#include "MaterialData.h"
#include "ThemeLoader.h"
#include "WellData.h"
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>

namespace {
enum Step { Grid, Materials, BCs, Wells, Run };  // row order; Run must stay last
enum Tab { General, Setting, Control };           // left tab indices

struct StepInfo {
  const char* name;
  Tab tab;                 // left tab that edits this step
  const char* countLabel;  // "%1" is the count; null for Run, which has none
  const char* hint;
};
constexpr StepInfo kSteps[] = {
    {"Grid", General, "%1 cells", "General tab: create a uniform grid or open a project."},
    {"Materials", Setting, "%1 defined", "Setting tab: define materials, then assign them to cells."},
    {"BCs", Setting, "%1 defined", "Setting tab: define boundary conditions, then assign them to nodes."},
    {"Wells", Control, "%1 wells", "Edit > Well: add pumping and monitoring wells."},
    {"Run", Control, nullptr, "Control tab: check the settings, then run the simulation."},
};

struct StepState {
  int count;  // items defined; the Run step has no count
  bool done;
};

StepState stateOf(const int step, const bool runSucceeded) {
  auto& project = Module::ProjectManager::instance();
  int count = 0;
  switch (step) {
    case Grid:
      count = project.gridData().totalCells();
      break;
    case Materials: {  // id 0 is the built-in "Not_Used" entry
      const auto& all = project.materialData().getAllMaterials();
      count = static_cast<int>(std::count_if(all.begin(), all.end(), [](const auto& m) { return m.id() != 0; }));
      break;
    }
    case BCs:
      count = project.bcData().bcCount();
      break;
    case Wells:
      count = project.wellData().wellCount();
      break;
    default:  // Run: no count, done once a run succeeded since the last project change
      return {0, runSucceeded};
  }
  return {count, count > 0};
}

QString detail(const int step, const int count, const bool runSucceeded) {
  if (kSteps[step].countLabel) return QString(kSteps[step].countLabel).arg(count);
  return runSucceeded ? QStringLiteral("last run succeeded") : QStringLiteral("run from the Control tab");
}
}  // namespace

WorkflowGuide::WorkflowGuide(QTabWidget* tabs, QWidget* parent) : QWidget(parent), tabs_(tabs) {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(4, 4, 4, 4);
  layout->setSpacing(2);
  for (int i = 0; i < StepCount; ++i) {
    auto* row = new QPushButton(this);
    Theme::setRole(row, "workflowRow");
    row->setFlat(true);
    row->setToolTip(kSteps[i].hint);
    connect(row, &QPushButton::clicked, this, [this, i] { tabs_->setCurrentIndex(kSteps[i].tab); });
    layout->addWidget(row);
    rows_[i] = row;
  }
  next_ = new QPushButton(this);
  Theme::setRole(next_, "primary");
  connect(next_, &QPushButton::clicked, this, [this] { tabs_->setCurrentIndex(kSteps[nextStep_].tab); });
  layout->addWidget(next_);
  refresh();
}

void WorkflowGuide::setRunSucceeded(const bool succeeded) {
  runSucceeded_ = succeeded;
  refresh();
}

void WorkflowGuide::refresh() {
  nextStep_ = Run;
  bool found = false;
  bool gridDone = false;
  for (int i = 0; i < StepCount; ++i) {
    const StepState state = stateOf(i, runSucceeded_);
    rows_[i]->setText(QString("%1  %2   (%3)")
                          .arg(state.done ? QStringLiteral("✓") : QStringLiteral("○"), kSteps[i].name,
                               detail(i, state.count, runSucceeded_)));
    if (i == Run) {
      rows_[i]->setEnabled(gridDone);  // same rule as the Run action: needs a grid
    }
    gridDone = gridDone || (i == Grid && state.done);
    if (!found && !state.done) {
      nextStep_ = i;
      found = true;
    }
  }
  next_->setText(QString("Next: %1").arg(kSteps[nextStep_].name));
  next_->setToolTip(kSteps[nextStep_].hint);
}

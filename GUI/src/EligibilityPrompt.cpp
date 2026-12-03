#include "EligibilityPrompt.h"
#include <QCoreApplication>
#include <QMessageBox>

namespace EligibilityPrompt {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("EligibilityPrompt", text); }
}

bool confirmRun(QWidget* parent, const Module::SimulationEligibility& eligibility) {
  switch (Module::runStep(eligibility)) {
  case Module::EligibilityStep::Stop:
    QMessageBox::critical(parent, tr("Cannot Run Simulation"), eligibility.blocking.join("\n\n"));
    return false;
  case Module::EligibilityStep::Confirm:
    return QMessageBox::warning(parent, tr("Simulation Input Warning"),
                                eligibility.advisory.join("\n\n") + tr("\n\nContinue to Run anyway?"),
                                QMessageBox::Ignore | QMessageBox::Cancel, QMessageBox::Cancel) ==
           QMessageBox::Ignore;
  case Module::EligibilityStep::Proceed:
    break;
  }
  return true;
}

bool confirmSave(QWidget* parent, const Module::SimulationEligibility& eligibility) {
  if (Module::saveStep(eligibility) == Module::EligibilityStep::Proceed) return true;
  return QMessageBox::warning(parent, tr("Simulation Input Warning"),
                              eligibility.all().join("\n\n") + tr("\n\nSave the Project as a draft?"),
                              QMessageBox::Save | QMessageBox::Cancel, QMessageBox::Save) == QMessageBox::Save;
}

} // namespace EligibilityPrompt

#include "EligibilityPrompt.h"
#include <QCoreApplication>
#include <QMessageBox>
#include <QPushButton>

namespace EligibilityPrompt {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("EligibilityPrompt", text); }
}

bool askToProceed(QWidget* parent, const QString& title, const QString& text, const QString& proceedLabel) {
  QMessageBox box(QMessageBox::Warning, title, text, QMessageBox::NoButton, parent);
  auto* proceed = box.addButton(proceedLabel, QMessageBox::AcceptRole);
  box.setDefaultButton(box.addButton(QMessageBox::Cancel));
  box.exec();
  return box.clickedButton() == proceed;
}

bool confirmRun(QWidget* parent, const Module::SimulationEligibility& eligibility) {
  switch (Module::runStep(eligibility)) {
  case Module::EligibilityStep::Stop:
    QMessageBox::critical(parent, tr("Cannot Run Simulation"), eligibility.blocking.join("\n\n"));
    return false;
  case Module::EligibilityStep::Confirm:
    return askToProceed(parent, tr("Simulation Input Warning"),
                        eligibility.advisory.join("\n\n") + tr("\n\nContinue to Run anyway?"), tr("Run Anyway"));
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

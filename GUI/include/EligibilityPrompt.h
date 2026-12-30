#pragma once
#include "SimulationEligibility.h"

class QString;
class QWidget;

namespace EligibilityPrompt {

// The one place Run and Save show eligibility to the user. Returns true to proceed.
bool confirmRun(QWidget* parent, const Module::SimulationEligibility& eligibility);
bool confirmSave(QWidget* parent, const Module::SimulationEligibility& eligibility);

} // namespace EligibilityPrompt

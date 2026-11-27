#pragma once

#include "ProjectViewState.h"

class LegendPanel;
class ViewPanel;
class VTKView;

/// Moves view settings between the widgets and a ProjectViewState.
/// Any of the three pointers may be null; that part is skipped.
namespace ViewStateIO {

/// Reads the current view settings from the widgets.
ProjectViewState capture(const VTKView* view, const ViewPanel* viewPanel, const LegendPanel* legend);

/// Applies a state loaded from a .vvw file (View > Load View) to the widgets.
void apply(VTKView* view, ViewPanel* viewPanel, LegendPanel* legend, const ProjectViewState& state);

} // namespace ViewStateIO

#pragma once

class QString;
class QWidget;

namespace ProceedPrompt {

// A warning with a named proceed button and a default Cancel. Returns true only for the proceed button.
bool ask(QWidget* parent, const QString& title, const QString& text, const QString& proceedLabel);

} // namespace ProceedPrompt

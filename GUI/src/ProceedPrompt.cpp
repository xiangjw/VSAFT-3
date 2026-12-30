#include "ProceedPrompt.h"
#include <QMessageBox>
#include <QPushButton>

namespace ProceedPrompt {

bool ask(QWidget* parent, const QString& title, const QString& text, const QString& proceedLabel) {
  QMessageBox box(QMessageBox::Warning, title, text, QMessageBox::NoButton, parent);
  auto* proceed = box.addButton(proceedLabel, QMessageBox::AcceptRole);
  box.setDefaultButton(box.addButton(QMessageBox::Cancel));
  box.exec();
  return box.clickedButton() == proceed;
}

} // namespace ProceedPrompt

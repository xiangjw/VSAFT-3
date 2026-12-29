#pragma once

#include <QSize>

class QDialog;

namespace DialogSizing {

/// Opens a dialog at the size the user last left it at, or at preferred when none is saved.
/// The size is clamped to 90% of the primary screen and saved when the dialog finishes.
void rememberSize(QDialog* dialog, const char* key, QSize preferred);

}  // namespace DialogSizing

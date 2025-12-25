#pragma once
#include <QDialog>

/**
 * @brief The AboutDialog class displays information about the application
 */
class AboutDialog : public QDialog {
    Q_OBJECT

public:
    /**
     * @brief Constructs an about dialog
     * @param title Dialog window title
     * @param text Content text to display
     * @param parent Parent widget
     */
    AboutDialog(const QString& title, const QString& text, QWidget* parent = nullptr);

    ~AboutDialog() override = default;
};

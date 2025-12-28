#pragma once

#include <QDialog>

class QTableWidget;

/**
 * @brief Dialog for viewing and editing initial conditions table
 */
class InitialConditionTableDialog : public QDialog {
    Q_OBJECT

public:
    explicit InitialConditionTableDialog(QWidget* parent = nullptr);

    void loadTable();
    void saveTable();

private:
    void setupUI();

    QTableWidget* tableNodes_{nullptr};
    bool isLoading_{false};
};
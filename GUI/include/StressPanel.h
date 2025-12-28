#pragma once

#include <QWidget>

class QTableWidget;
class QPushButton;
class QTextEdit;

/**
 * @brief Panel for configuring well stress assignments
 * Manages how each well is used (pumping/monitoring) with time series data
 */
class StressPanel : public QWidget {
    Q_OBJECT

public:
    explicit StressPanel(QWidget* parent = nullptr);

signals:
    void signalStressesChanged();

private slots:
    void onConfigureWells();
    void onStressSelectionChanged();

private:
    void setupUI();
    void refreshTable();
    void showWellConfigDialog(int wellId);
    
    QTableWidget* tblStresses_{nullptr};
    QPushButton* btnConfigureWells_{nullptr};
    QTextEdit* txtInfo_{nullptr};
};
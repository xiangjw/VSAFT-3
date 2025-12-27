#pragma once

#include <QWidget>

class QTableWidget;
class QPushButton;
class QTextEdit;

/**
 * @brief Stress period management panel - Simplified design
 */
class StressPanel : public QWidget {
    Q_OBJECT

public:
    explicit StressPanel(QWidget* parent = nullptr);
    ~StressPanel() override = default;

signals:
    void signalStressesChanged();

private slots:
    void onAddStress();
    void onEditStress();
    void onDuplicateStress();
    void onRemoveStress();
    void onConfigureWells();
    void onMoveUp();
    void onMoveDown();
    void onStressSelectionChanged();

private:
    void setupUI();
    void refreshTable();
    void showWellConfigDialog(int stressId);
    
    QTableWidget* tblStresses_{nullptr};
    QPushButton* btnAdd_{nullptr};
    QPushButton* btnEdit_{nullptr};
    QPushButton* btnDuplicate_{nullptr};
    QPushButton* btnRemove_{nullptr};
    QPushButton* btnConfigureWells_{nullptr};
    QPushButton* btnMoveUp_{nullptr};
    QPushButton* btnMoveDown_{nullptr};
    QTextEdit* txtInfo_{nullptr};
};
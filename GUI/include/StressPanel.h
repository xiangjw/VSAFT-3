#pragma once

#include <QWidget>

class QTableWidget;
class QPushButton;
class QTextEdit;

/**
 * @brief Panel for managing stress scenarios
 * Each stress represents a complete pumping test setup
 */
class StressPanel : public QWidget {
    Q_OBJECT

public:
    explicit StressPanel(QWidget* parent = nullptr);

signals:
    void signalStressesChanged();

private slots:
    void onAddStress();
    void onEditStress();        // Combined edit & configure wells
    void onDuplicateStress();
    void onRemoveStress();
    void onMoveUp();
    void onMoveDown();
    void onStressSelectionChanged();

private:
    void setupUI();
    void refreshTable();
    void showStressEditDialog(int stressId);  // Renamed from showWellConfigDialog
    
    QTableWidget* tblStresses_{nullptr};
    QPushButton* btnAdd_{nullptr};
    QPushButton* btnEdit_{nullptr};       // Combined button
    QPushButton* btnDuplicate_{nullptr};
    QPushButton* btnRemove_{nullptr};
    QPushButton* btnMoveUp_{nullptr};
    QPushButton* btnMoveDown_{nullptr};
    QTextEdit* txtInfo_{nullptr};
};
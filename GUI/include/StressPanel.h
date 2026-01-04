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
    void signalCurrentStressChanged(int stressId);

private slots:
    void onAddStress();
    void onEditStress();
    void onDuplicateStress();
    void onRemoveStress();
    void onStressSelectionChanged();

private:
    void setupUI();
    void refreshTable();
    void showStressEditDialog(int stressId);
    void ensureStressSelected();
    void updateInfoPanel(int stressId);

    QTableWidget* tblStresses_{nullptr};
    QPushButton* btnAdd_{nullptr};
    QPushButton* btnEdit_{nullptr};
    QPushButton* btnDuplicate_{nullptr};
    QPushButton* btnRemove_{nullptr};
    QTextEdit* txtInfo_{nullptr};
};
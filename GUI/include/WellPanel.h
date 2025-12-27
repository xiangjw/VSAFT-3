#pragma once

#include <QWidget>

class QTableWidget;
class QPushButton;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QTextEdit;

/**
 * @brief Well management panel
 * Create, edit, and manage wells (pumping, injection, monitoring)
 */
class WellPanel : public QWidget {
    Q_OBJECT

public:
    explicit WellPanel(QWidget* parent = nullptr);
    ~WellPanel() override = default;

signals:
    void signalWellsChanged();

private slots:
    void onAddWell();
    void onEditWell();
    void onRemoveWell();
    void onWellSelectionChanged();
    void onAssignToGrid();

private:
    void setupUI();
    void loadWells();
    void refreshWellTable();
    
    // Well list
    QTableWidget* tblWells_{nullptr};
    QPushButton* btnAdd_{nullptr};
    QPushButton* btnEdit_{nullptr};
    QPushButton* btnRemove_{nullptr};
    QPushButton* btnAssignToGrid_{nullptr};
    
    // Quick info display
    QTextEdit* txtInfo_{nullptr};
};
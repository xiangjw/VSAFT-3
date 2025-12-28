#pragma once

#include <QWidget>

class QGroupBox;
class QTableWidget;
class QPushButton;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QCheckBox;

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

private:
    void setupUI();
    void loadWells();
    void refreshWellTable();
    
    // Well management group
    QGroupBox* wellGroup_{nullptr};
    QTableWidget* tblWells_{nullptr};
    QPushButton* btnAdd_{nullptr};
    QPushButton* btnEdit_{nullptr};
    QPushButton* btnRemove_{nullptr};
};
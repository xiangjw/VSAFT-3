#pragma once

#include <QWidget>

class QTableWidget;
class QPushButton;
class QTextEdit;

/**
 * @brief Hard data management panel
 * Manage field measurements of hydrogeological properties
 */
class HardDataPanel : public QWidget {
    Q_OBJECT

public:
    explicit HardDataPanel(QWidget* parent = nullptr);
    ~HardDataPanel() override = default;

signals:
    void signalHardDataChanged();

private slots:
    void onAddPoint();
    void onEditPoint();
    void onRemovePoint();
    void onImportCSV();
    void onExportCSV();
    void onSelectionChanged();

private:
    void setupUI();
    void refreshTable();
    
    QTableWidget* tblHardData_{nullptr};
    QPushButton* btnAdd_{nullptr};
    QPushButton* btnEdit_{nullptr};
    QPushButton* btnRemove_{nullptr};
    QPushButton* btnImport_{nullptr};
    QPushButton* btnExport_{nullptr};
    QTextEdit* txtInfo_{nullptr};
};
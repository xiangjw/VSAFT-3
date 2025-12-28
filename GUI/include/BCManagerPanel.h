#pragma once

#include <QWidget>
#include <QGroupBox>

class QTableWidget;
class QTableWidgetItem;
class QPushButton;

class BCManagerPanel : public QWidget {
    Q_OBJECT

public:
    explicit BCManagerPanel(QWidget* parent = nullptr);
    ~BCManagerPanel() override = default;

signals:
    void signalBCModified();

private slots:
    void onBCSelectionChanged();
    void onBCItemChanged(QTableWidgetItem* item);
    void onBCCellDoubleClicked(int row, int column);
    void onAddBC();
    void onRemoveBC();
    void onEditBC();

private:
    void setupUI();
    void refreshBCList();

    QTableWidget* bcTable_{nullptr};
    QPushButton* btnAdd_{nullptr};
    QPushButton* btnRemove_{nullptr};
    QPushButton* btnEdit_{nullptr};
};

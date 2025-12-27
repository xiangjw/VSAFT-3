#pragma once

#include <QWidget>

class QDoubleSpinBox;
class QPushButton;
class QGroupBox;
class QLabel;

/**
 * @brief Initial condition panel for Setting tab
 * Allows setting uniform initial head and concentration
 */
class InitialConditionPanel : public QWidget {
    Q_OBJECT

public:
    explicit InitialConditionPanel(QWidget* parent = nullptr);
    ~InitialConditionPanel() override = default;

signals:
    void signalInitialConditionsChanged();

private slots:
    void onApplyUniform();
    void onApplyToSelection();

private:
    void setupUI();
    void loadInitialConditions();
    void saveInitialConditions();

    QGroupBox* uniformGroup_{nullptr};
    QDoubleSpinBox* spnUniformHead_{nullptr};
    QDoubleSpinBox* spnUniformConcentration_{nullptr};
    QPushButton* btnApplyUniform_{nullptr};
    
    QGroupBox* selectionGroup_{nullptr};
    QDoubleSpinBox* spnSelectionHead_{nullptr};
    QDoubleSpinBox* spnSelectionConcentration_{nullptr};
    QPushButton* btnApplyToSelection_{nullptr};
    
    QLabel* lblInfo_{nullptr};
};
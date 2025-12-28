#pragma once

#include <QDialog>
#include "BoundaryConditionData.h"  // Include complete definition

class QLineEdit;
class QCheckBox;
class QRadioButton;
class QTableWidget;
class QPushButton;
class QGroupBox;

class BoundaryConditionDialog : public QDialog {
    Q_OBJECT

public:
    explicit BoundaryConditionDialog(Model::BoundaryConditionDefinition* bc, QWidget* parent = nullptr);
    ~BoundaryConditionDialog() override = default;

private slots:
    void onAccept();
    void onFlowActiveChanged(int state);
    void onSoluteActiveChanged(int state);
    void onAddFlowTimeStep();
    void onRemoveFlowTimeStep();
    void onAddSoluteTimeStep();
    void onRemoveSoluteTimeStep();

private:
    void setupUI();
    void loadValues();
    void saveValues();

    Model::BoundaryConditionDefinition* bc_;
    Model::BoundaryConditionDefinition backup_;  // Now OK because complete type is available

    // General
    QLineEdit* txtName_{nullptr};
    
    // Flow BC
    QGroupBox* flowGroup_{nullptr};
    QCheckBox* chkFlowActive_{nullptr};
    QRadioButton* rbHead_{nullptr};
    QRadioButton* rbFlux_{nullptr};
    QTableWidget* flowTimeTable_{nullptr};
    QPushButton* btnAddFlowTime_{nullptr};
    QPushButton* btnRemoveFlowTime_{nullptr};
    
    // Solute BC
    QGroupBox* soluteGroup_{nullptr};
    QCheckBox* chkSoluteActive_{nullptr};
    QRadioButton* rbConcentration_{nullptr};
    QRadioButton* rbConcFlux_{nullptr};
    QTableWidget* soluteTimeTable_{nullptr};
    QPushButton* btnAddSoluteTime_{nullptr};
    QPushButton* btnRemoveSoluteTime_{nullptr};
};
#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QTableWidget>
#include <QGroupBox>
#include "BoundaryConditionData.h"

/**
 * @brief Dialog for creating/editing boundary condition definitions
 * 
 * Features:
 * - BC name (auto-generated: BC1, BC2, BC3...)
 * - BC type selection (6 types)
 * - Flow BC parameters (Head/Flux)
 * - Transport BC parameters (Conc./Conc. Flux)
 * - Time-varying values table
 * - Color picker
 */
class BCDefinitionDialog : public QDialog {
    Q_OBJECT

public:
    explicit BCDefinitionDialog(int bcId = -1, QWidget* parent = nullptr);
    ~BCDefinitionDialog() override = default;

private slots:
    void onBCTypeChanged(int index);
    void onFlowActiveChanged(int state);
    void onTransportActiveChanged(int state);
    void onAddTimeValueClicked();
    void onDeleteTimeValueClicked();
    void onColorButtonClicked();
    void onAccepted();

private:
    void setupUI();
    void loadBCData();
    void updateUIForBCType();
    void populateTimeValueTable(const Model::BCDefinition& bcDef, QTableWidget* table);
    void extractTimeValues(QTableWidget* table, Model::BCDefinition& bcDef);
    void updateColorButton();  // ? Helper to show color on button

    int bcId_;
    Model::BoundaryCondition currentBC_;
    QColor selectedColor_;

    // UI Components
    QLineEdit* nameEdit_;
    QComboBox* typeCombo_;
    QPushButton* colorButton_;

    QGroupBox* flowGroup_;
    QCheckBox* flowActiveCheck_;
    QTableWidget* flowTimeTable_;
    QPushButton* addFlowTimeButton_;
    QPushButton* deleteFlowTimeButton_;

    QGroupBox* transportGroup_;
    QCheckBox* transportActiveCheck_;
    QTableWidget* transportTimeTable_;
    QPushButton* addTransportTimeButton_;
    QPushButton* deleteTransportTimeButton_;

    QPushButton* okButton_;
    QPushButton* cancelButton_;
};
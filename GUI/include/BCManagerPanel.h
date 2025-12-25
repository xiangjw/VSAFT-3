#pragma once

#include <QWidget>
#include "Types.h"

// Forward declarations
class QListWidget;
class QPushButton;
class QComboBox;
class QTableWidget;
class QLineEdit;
class QCheckBox;

namespace Model {
    struct BoundaryConditionDefinition;
}

/**
 * @brief Panel for managing boundary conditions
 */
class BCManagerPanel : public QWidget {
    Q_OBJECT

public:
    explicit BCManagerPanel(QWidget* parent = nullptr);
    ~BCManagerPanel() override = default;

signals:
    void signalStartFacePicking();
    void signalStartNodePicking();
    void signalSelectFaceGroup(FaceGroup group);

public slots:
    void onFacePicked(long volumeCellId, long surfaceCellId);
    void onNodePicked(long nodeId);

private slots:
    void onAddBC();
    void onEditBC();
    void onDeleteBC();
    void onAssignToSelected();
    void onClearSelection();
    void onBCListSelectionChanged();
    void onAddTimeValue();
    void onRemoveTimeValue();
    void onUpdateBC();

private:
    void setupUI();
    void updateBCList();
    void updateTimeValueTable();
    void clearBCDetails();
    void loadBCForEditing(int bcDefinitionId);
    
    // Helper: Get current BC definition from UI
    Model::BoundaryConditionDefinition getBCFromUI() const;
    
    // UI Components - BC List
    QListWidget* bcListWidget_{nullptr};
    QPushButton* btnAddBC_{nullptr};
    QPushButton* btnEditBC_{nullptr};
    QPushButton* btnDeleteBC_{nullptr};
    
    // UI Components - BC Details
    QLineEdit* nameEdit_{nullptr};
    QCheckBox* chkIsFlux_{nullptr};          // Water: Head vs Flux
    QCheckBox* chkIsSoluteFlux_{nullptr};    // Solute: Concentration vs Flux
    QCheckBox* chkActive_{nullptr};
    QPushButton* btnColor_{nullptr};
    
    // UI Components - Time Values
    QTableWidget* waterTimeTable_{nullptr};
    QTableWidget* soluteTimeTable_{nullptr};
    QPushButton* btnAddWaterTime_{nullptr};
    QPushButton* btnRemoveWaterTime_{nullptr};
    QPushButton* btnAddSoluteTime_{nullptr};
    QPushButton* btnRemoveSoluteTime_{nullptr};
    
    // UI Components - Assignment
    QPushButton* btnPickFaces_{nullptr};
    QPushButton* btnPickNodes_{nullptr};
    QComboBox* faceGroupCombo_{nullptr};
    QPushButton* btnSelectFaceGroup_{nullptr};
    QPushButton* btnAssign_{nullptr};
    QPushButton* btnClearSelection_{nullptr};
    
    // State
    int currentBCDefinitionId_{-1};
    std::vector<long> selectedFaces_;
    std::vector<long> selectedNodes_;
    QColor currentColor_{200, 100, 100};
};

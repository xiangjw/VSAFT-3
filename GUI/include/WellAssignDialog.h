#pragma once

#include <QDialog>
#include <map>
#include <memory>
#include <QString>

class QTableWidget;
class QPushButton;
class QCheckBox;
class QLineEdit;

namespace Model {
    struct WellStressAssignment;
}

/**
 * @brief Combined dialog for editing stress properties and configuring wells
 * Replaces separate stress edit dialog and well config dialog
 */
class WellAssignDialog : public QDialog {
    Q_OBJECT

public:
    explicit WellAssignDialog(int stressId, QWidget* parent = nullptr);
    ~WellAssignDialog() override;
    
    // Get modified data
    const std::map<int, Model::WellStressAssignment>& getAssignments() const;
    QString getStressName() const;
    bool getStressActive() const;

private slots:
    void onWellSelectionChanged();
    void onPumpingToggled(int state);
    void onMonitoringToggled(int state);
    void onFlowToggled(int state);
    void onSoluteToggled(int state);
    void onHeadToggled(int state);
    void onConcentrationToggled(int state);
    void onMoistureToggled(int state);
    void onEditFlowData();
    void onEditSoluteData();
    void onEditHeadData();
    void onEditConcentrationData();
    void onEditMoistureData();

private:
    void setupUI();
    void loadStress();
    void loadWells();
    void updateWellView(int wellId);
    void saveCurrentWell();
    
    int stressId_{-1};
    int currentWellId_{-1};
    
    // PIMPL pattern to hide incomplete type from MOC
    std::unique_ptr<std::map<int, Model::WellStressAssignment>> assignments_;
    
    // Stress properties (top of dialog)
    QLineEdit* txtName_{nullptr};
    QCheckBox* chkActive_{nullptr};
    
    // Well list and config (bottom of dialog)
    QTableWidget* tblWells_{nullptr};
    
    // Pumping group
    QCheckBox* chkPumping_{nullptr};
    QCheckBox* chkFlow_{nullptr};
    QCheckBox* chkSolute_{nullptr};
    QPushButton* btnFlow_{nullptr};
    QPushButton* btnSolute_{nullptr};
    
    // Monitoring group
    QCheckBox* chkMonitoring_{nullptr};
    QCheckBox* chkHead_{nullptr};
    QCheckBox* chkConcentration_{nullptr};
    QCheckBox* chkMoisture_{nullptr};
    QPushButton* btnHead_{nullptr};
    QPushButton* btnConcentration_{nullptr};
    QPushButton* btnMoisture_{nullptr};
};
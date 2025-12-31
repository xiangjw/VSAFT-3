#pragma once

#include <QWidget>
#include "Types.h"

class QGroupBox;
class QPushButton;
class QCheckBox;
class QComboBox;
class QLabel;

/**
 * @brief View control panel for 3D visualization
 * Contains camera controls, selection modes, clipping planes, and display options
 */
class ViewPanel : public QWidget {
    Q_OBJECT

public:
    explicit ViewPanel(QWidget* parent = nullptr);
    ~ViewPanel() override = default;

    void updateWellLegend(int notAssigned, int pumping, int monitoring, int both);

signals:
    // Camera controls
    void signalDefaultView();
    void signalSetView(ViewDirection direction);
    
    // Selection modes
    void signalEnableNodePicking();
    void signalEnableCellPicking();
    void signalClearSelection();
    
    // Display options
    void signalToggleCellBoundaries(bool enabled);
    
    // Clipping
    void signalClipEnabled(Axis axis, bool enabled);
    void signalClipPosition(Axis axis, double normalized);
    void signalClipFromMin(Axis axis, bool fromMin);

private slots:
    void onSelectionModeChanged();
    void onViewDirectionChanged(int index);

private:
    void setupUI();
    
    // Camera controls
    QGroupBox* cameraGroup_{nullptr};
    QPushButton* btnDefaultView_{nullptr};
    QComboBox* cmbViewDirection_{nullptr};
    
    // Selection controls
    QGroupBox* selectionGroup_{nullptr};
    QPushButton* btnPickNode_{nullptr};
    QPushButton* btnPickCell_{nullptr};
    QPushButton* btnClearSelection_{nullptr};
    
    // Display options
    QGroupBox* displayGroup_{nullptr};
    QCheckBox* chkShowBoundaries_{nullptr};
    
    // Clipping controls
    QGroupBox* clippingGroup_{nullptr};
    QCheckBox* chkClipX_{nullptr};
    QCheckBox* chkClipY_{nullptr};
    QCheckBox* chkClipZ_{nullptr};

    // Well legend
    QGroupBox* wellLegendGroup_{nullptr};
    QLabel* lblNotAssignedWells_{nullptr};
    QLabel* lblPumpingWells_{nullptr};
    QLabel* lblMonitoringWells_{nullptr};
    QLabel* lblBothWells_{nullptr};
};
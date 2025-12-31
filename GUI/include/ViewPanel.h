#pragma once

#include <QWidget>
#include "Types.h"

class QGroupBox;
class QPushButton;
class QCheckBox;
class QComboBox;
class QLabel;
class QSpinBox;

/**
 * @brief View control panel for 3D visualization
 * Contains camera controls, selection modes, layer controls, and display options
 */
class ViewPanel : public QWidget {
    Q_OBJECT

public:
    explicit ViewPanel(QWidget* parent = nullptr);
    ~ViewPanel() override = default;

    void updateWellLegend(int notAssigned, int pumping, int monitoring, int both);
    
    /**
     * @brief Update layer range when grid changes
     * @param maxLayers Maximum number of layers in current view direction
     */
    void updateLayerRange(int maxLayers);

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
    void signalToggleGridLines(bool enabled);
    
    // Layer visibility
    void signalLayerRangeChanged(int minLayer, int maxLayer);

private slots:
    void onSelectionModeChanged();
    void onViewDirectionChanged(int index);
    void onMinLayerChanged(int value);
    void onMaxLayerChanged(int value);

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
    QCheckBox* chkShowGridLines_{nullptr};
    
    // Layer visibility controls
    QGroupBox* layerGroup_{nullptr};
    QLabel* lblMinLayer_{nullptr};
    QSpinBox* spinMinLayer_{nullptr};
    QLabel* lblMaxLayer_{nullptr};
    QSpinBox* spinMaxLayer_{nullptr};

    // Well legend
    QGroupBox* wellLegendGroup_{nullptr};
    QLabel* lblNotAssignedWells_{nullptr};
    QLabel* lblPumpingWells_{nullptr};
    QLabel* lblMonitoringWells_{nullptr};
    QLabel* lblBothWells_{nullptr};
};
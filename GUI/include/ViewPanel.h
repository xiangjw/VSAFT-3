#pragma once

#include <QWidget>
#include <QSpinBox>
#include "Types.h"


class QGroupBox;
class QPushButton;
class QCheckBox;
class QComboBox;
class QLabel;

class ViewPanel : public QWidget {
    Q_OBJECT

public:
    enum class PickingMode {
        None,
        Node,
        Cell,
        Polygon
    };

    explicit ViewPanel(QWidget* parent = nullptr);
    ~ViewPanel() override = default;

    void updateWellLegend(int notAssigned, int pumping, int monitoring, int both);
    void updateLayerRange(int maxLayers);
    
    void setViewDirection(ViewDirection direction);
    
    // Getters for layer range
    int getMinLayer() const { return spinMinLayer_ ? spinMinLayer_->value() : 1; }
    int getMaxLayer() const { return spinMaxLayer_ ? spinMaxLayer_->value() : 1; }

    // NEW: Set layer range programmatically
    void setLayerRange(int minLayer, int maxLayer);

    // Display settings
    bool getShowCellBoundaries() const;
    void setShowCellBoundaries(bool show);

    // NEW: Public methods for external control
    void setPickingMode(PickingMode mode);
    void clearSelection();
    PickingMode currentPickingMode() const { return currentPickingMode_; }

signals:
    void signalDefaultView();
    void signalSetView(ViewDirection direction);
    
    void signalEnableNodePicking();
    void signalEnableCellPicking();
    void signalEnablePolygonSelection();
    void signalClearSelection();
    
    void signalToggleCellBoundaries(bool show);

    void signalLayerRangeChanged(int minLayer, int maxLayer);
    void signalApplyToAllLayersChanged(bool enabled);
    void signalPickingModeChanged(PickingMode mode);  // NEW: Notify mode change

private slots:
    void onSelectionModeChanged();
    void onViewDirectionChanged(int index);
    void onMinLayerChanged(int value);
    void onMaxLayerChanged(int value);

private:
    void setupUI();
    
    QGroupBox* cameraGroup_{nullptr};
    QPushButton* btnDefaultView_{nullptr};
    QComboBox* cmbViewDirection_{nullptr};
    QLabel* lblMinLayer_{nullptr};
    QSpinBox* spinMinLayer_{nullptr};
    QLabel* lblMaxLayer_{nullptr};
    QSpinBox* spinMaxLayer_{nullptr};
    
    QGroupBox* selectionGroup_{nullptr};
    QPushButton* btnPickNode_{nullptr};
    QPushButton* btnPickCell_{nullptr};
    QPushButton* btnPolygonSelect_{nullptr};
    QPushButton* btnClearSelection_{nullptr};
    QCheckBox* chkApplyAllLayers_{nullptr};
    
    QGroupBox* displayGroup_{nullptr};
    QCheckBox* chkShowBoundaries_{nullptr};
    QCheckBox* chkShowGridLines_{nullptr};

    QGroupBox* wellLegendGroup_{nullptr};
    QLabel* lblNotAssignedWells_{nullptr};
    QLabel* lblPumpingWells_{nullptr};
    QLabel* lblMonitoringWells_{nullptr};
    QLabel* lblBothWells_{nullptr};

    PickingMode currentPickingMode_{PickingMode::None};
};
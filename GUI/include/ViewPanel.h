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
    void onViewDirectionChanged(int index);  // ADD THIS

private:
    void setupUI();
    
    // Camera controls
    QGroupBox* cameraGroup_{nullptr};
    QPushButton* btnDefaultView_{nullptr};
    QComboBox* cmbViewDirection_{nullptr};  // CHANGED: Use combobox instead of 3 buttons
    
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
};
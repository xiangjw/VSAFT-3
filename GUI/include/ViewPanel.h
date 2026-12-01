#pragma once

#include <QSpinBox>
#include "GridLayers.h"
#include "Types.h"


class QGroupBox;
class QPushButton;
class QCheckBox;
class QComboBox;
class QLabel;
class QLayout;
class QVBoxLayout;

class ViewPanel : public QWidget {
  Q_OBJECT

public:
  explicit ViewPanel(QWidget* parent = nullptr);
  ~ViewPanel() override = default;

  void addAssignmentControls(QLayout* controls);
  void addVisibilityControls(QVBoxLayout* layout);
  void updateWellLegend(int notAssigned, int pumping, int monitoring, int both) const;
  void updateLayerRange(int maxLayers);
  /// New layer count after a grid edit: keep the user's range (GridLayers::rangeAfterEdit) and tell the viewport.
  void keepLayerRange(int maxLayers);

  void setViewDirection(ViewDirection direction) const;
  void showCustomView() const; // combo shows "Custom" after the camera is rotated off a named view

  // Getters for layer range
  int getMinLayer() const { return spinMinLayer_ ? spinMinLayer_->value() : 1; }
  int getMaxLayer() const { return spinMaxLayer_ ? spinMaxLayer_->value() : 1; }

  // NEW: Set layer range programmatically
  void setLayerRange(int minLayer, int maxLayer);
  void setLayerRange(int minLayer, int maxLayer, int layerCount);

  // Display settings
  bool getShowCellBoundaries() const;
  void setShowCellBoundaries(bool show) const;

  // NEW: Public methods for external control
  void setPickingMode(SelectionMode mode);
  void showPickingMode(SelectionMode mode, SelectionMode target);
  void clearSelection();

signals:
  void signalDefaultView();
  void signalSetView(ViewDirection direction);

  void signalEnableNodePicking();
  void signalEnableCellPicking();
  void signalEnablePolygonSelection(); // ✅ NEW
  void signalDisablePickingMode();
  void signalClearSelection();

  void signalToggleCellBoundaries(bool show);

  void signalLayerRangeChanged(int minLayer, int maxLayer);
  void signalApplyToAllLayersChanged(bool enabled);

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
  QSpinBox* spinMinLayer_{nullptr};
  QSpinBox* spinMaxLayer_{nullptr};
  bool fullRange_{true};  ///< The user chose every layer; set by user/reset actions only, never inferred from clamped values
  GridLayers::LayerRange requestedRange_{1, 1};
  void refreshFullRange();
  void displayLayerRange(GridLayers::LayerRange range, int layerCount);

  QGroupBox* selectionGroup_{nullptr};
  QPushButton* btnPickNode_{nullptr};
  QPushButton* btnPickCell_{nullptr};
  QPushButton* btnPolygonSelect_{nullptr};
  QPushButton* btnClearSelection_{nullptr};
  QCheckBox* chkApplyAllLayers_{nullptr};

  QCheckBox* chkShowBoundaries_{nullptr};
  QCheckBox* chkShowGridLines_{nullptr};

  QGroupBox* wellLegendGroup_{nullptr};
  QLabel* lblNotAssignedWells_{nullptr};
  QLabel* lblPumpingWells_{nullptr};
  QLabel* lblMonitoringWells_{nullptr};
  QLabel* lblBothWells_{nullptr};

};

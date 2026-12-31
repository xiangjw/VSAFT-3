#pragma once

#include <QDoubleSpinBox>

class QSpinBox;
class QPushButton;
class QTableWidget;
class QGroupBox;
class QLabel;
class ProjectRefreshNotifier;

/**
 * @brief Panel for grid creation and editing
 * Shows grid dimensions and allows editing via table view
 */
class GridPanel : public QWidget {
  Q_OBJECT

public:
  explicit GridPanel(QWidget* parent = nullptr, ProjectRefreshNotifier* refreshNotifier = nullptr);
  ~GridPanel() override = default;

  // Update display when grid changes
  void updateGridInfo();

  // Ask for a new grid (File > New); emits signalCreateGrid if the user accepts a uniform grid
  void promptNewGrid();

signals:
  void signalCreateGrid(int nx, int ny, int nz, double dx, double dy, double dz);
  /// An Apply the project accepted (one undo step); the panel has applied it and reports the result itself.
  void signalAxisEditApplied();

public slots:
  // Emits signalCreateGrid with the Create Uniform Grid form's values (sidebar and viewport Create Grid buttons)
  void onCreateUniformGrid();

private slots:
  void onEditXSpacing();
  void onEditYSpacing();
  void onEditZSpacing();
  void onApplySpacing();

private:
  void setupUI();
  void showSpacingEditor(char direction, const QString& title);
  void fillSpacingTable();

  // Current direction being edited
  char currentDirection_{'X'};
  bool editorOpen_{false}; // the spacing editor is showing (the table's row count says nothing without a grid)

  // UI components
  QGroupBox* summaryGroup_{nullptr};
  QLabel* lblGridDimensions_{nullptr};
  QLabel* lblTotalCells_{nullptr};
  QLabel* lblDomainSize_{nullptr};
  QLabel* lblMinCellSize_{nullptr};
  QLabel* lblMaxCellSize_{nullptr};

  QGroupBox* createGroup_{nullptr};
  QSpinBox* spinNX_{nullptr};
  QSpinBox* spinNY_{nullptr};
  QSpinBox* spinNZ_{nullptr};
  QDoubleSpinBox* spinDX_{nullptr};
  QDoubleSpinBox* spinDY_{nullptr};
  QDoubleSpinBox* spinDZ_{nullptr};
  QPushButton* btnCreateGrid_{nullptr};

  QGroupBox* spacingGroup_{nullptr};
  QPushButton* btnEditX_{nullptr};
  QPushButton* btnEditY_{nullptr};
  QPushButton* btnEditZ_{nullptr};
  QTableWidget* spacingTable_{nullptr};
  QPushButton* btnApplySpacing_{nullptr};
};

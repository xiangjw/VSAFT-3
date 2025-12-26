#pragma once

#include <QWidget>
#include <vector>

// Forward declarations
class QTableWidget;
class QPushButton;
class QLabel;
class QGroupBox;
class QSpinBox;
class QDoubleSpinBox;

/**
 * @brief Panel for grid creation and editing
 * Shows grid dimensions and allows editing via table view
 */
class GridPanel : public QWidget {
    Q_OBJECT

public:
    explicit GridPanel(QWidget* parent = nullptr);
    ~GridPanel() override = default;

    // Update display when grid changes
    void updateGridInfo();

signals:
    void signalCreateGrid(int nx, int ny, int nz, double dx, double dy, double dz);
    void signalUpdateSpacing(char direction, const std::vector<double>& spacing);
    void signalRefineLayer(char direction, int layer, int refinementLevel);

private slots:
    void onCreateUniformGrid();
    void onEditXSpacing();
    void onEditYSpacing();
    void onEditZSpacing();
    void onApplySpacing();
    void onResetSpacing();
    void onRefineGrid();

private:
    void setupUI();
    void updateSummary();
    void showSpacingEditor(char direction, const QString& title);

    // UI Components - Summary
    QGroupBox* summaryGroup_{nullptr};
    QLabel* lblGridDimensions_{nullptr};
    QLabel* lblTotalCells_{nullptr};
    QLabel* lblDomainSize_{nullptr};
    QLabel* lblMinCellSize_{nullptr};
    QLabel* lblMaxCellSize_{nullptr};

    // UI Components - Quick Create
    QGroupBox* createGroup_{nullptr};
    QSpinBox* spinNX_{nullptr};
    QSpinBox* spinNY_{nullptr};
    QSpinBox* spinNZ_{nullptr};
    QDoubleSpinBox* spinDX_{nullptr};
    QDoubleSpinBox* spinDY_{nullptr};
    QDoubleSpinBox* spinDZ_{nullptr};
    QPushButton* btnCreateGrid_{nullptr};

    // UI Components - Spacing Editor
    QGroupBox* spacingGroup_{nullptr};
    QPushButton* btnEditX_{nullptr};
    QPushButton* btnEditY_{nullptr};
    QPushButton* btnEditZ_{nullptr};
    QTableWidget* spacingTable_{nullptr};
    QPushButton* btnApplySpacing_{nullptr};
    QPushButton* btnResetSpacing_{nullptr};

    // UI Components - Refinement
    QGroupBox* refineGroup_{nullptr};
    QPushButton* btnRefineGrid_{nullptr};

    // Current grid data
    int nx_{10}, ny_{10}, nz_{5};
    double dx_{1.0}, dy_{1.0}, dz_{1.0};
    std::vector<double> xSpacing_;
    std::vector<double> ySpacing_;
    std::vector<double> zSpacing_;
    char currentDirection_{'X'};
};
#pragma once

#include <QWidget>
#include <vector>
#include <QDoubleSpinBox>

class QSpinBox;
class QPushButton;
class QTableWidget;
class QGroupBox;
class QLabel;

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

    // Getter methods for spacing values
    double getDX() const { return spinDX_->value(); }
    double getDY() const { return spinDY_->value(); }
    double getDZ() const { return spinDZ_->value(); }

signals:
    void signalGridCreated(int nx, int ny, int nz);
    void signalCreateGrid(int nx, int ny, int nz, double dx, double dy, double dz);
    void signalUpdateSpacing(char direction, const std::vector<double>& spacing);
    void signalRefineLayer(char direction, int layer, unsigned char level);
    void signalGridDimensionsChanged(int nx, int ny, int nz);

private slots:
    void onCreateUniformGrid();
    void onEditXSpacing();
    void onEditYSpacing();
    void onEditZSpacing();
    void onApplySpacing();

private:
    void setupUI();
    void showSpacingEditor(char direction, const QString& title);

    // Grid dimensions
    int nx_{0};
    int ny_{0};
    int nz_{0};
    double dx_{1.0};
    double dy_{1.0};
    double dz_{1.0};

    // Current spacing for each direction
    std::vector<double> xSpacing_;
    std::vector<double> ySpacing_;
    std::vector<double> zSpacing_;

    // Current direction being edited
    char currentDirection_{'X'};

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
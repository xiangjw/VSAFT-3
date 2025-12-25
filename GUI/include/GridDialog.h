#pragma once

#include <QDialog>
#include <vector>

// Forward declarations
class QTabWidget;
class QSpinBox;
class QDoubleSpinBox;
class QTableWidget;
class QPushButton;
class QRadioButton;
class QGroupBox;
class QLineEdit;
class QLabel;

/**
 * @brief Comprehensive grid creation/editing dialog
 * Similar to old GeometryDialog but with modern UI
 */
class GridDialog : public QDialog {
    Q_OBJECT

public:
    enum GridType {
        Uniform,        // Uniform spacing
        Variable,       // Variable spacing
        FromFile        // Load from file
    };

    explicit GridDialog(QWidget* parent = nullptr);
    ~GridDialog() override = default;

    // Get grid configuration
    GridType getGridType() const { return gridType_; }
    
    // Uniform grid
    int getNX() const;
    int getNY() const;
    int getNZ() const;
    double getDX() const;
    double getDY() const;
    double getDZ() const;
    
    // Variable grid
    std::vector<double> getXSpacing() const { return xSpacing_; }
    std::vector<double> getYSpacing() const { return ySpacing_; }
    std::vector<double> getZSpacing() const { return zSpacing_; }
    
    // Origin
    double getOriginX() const;
    double getOriginY() const;
    double getOriginZ() const;

private slots:
    void onGenerateVariable();
    void onImportSpacing();
    void onValidateAndAccept();

private:
    void setupUI();
    void createUniformTab();
    void createVariableTab();
    void createFromFileTab();
    bool validateInput();
    void generateVariableSpacing(char direction);

    QTabWidget* tabWidget_{nullptr};
    
    // Uniform grid controls
    QSpinBox* spinNX_{nullptr};
    QSpinBox* spinNY_{nullptr};
    QSpinBox* spinNZ_{nullptr};
    QDoubleSpinBox* spinDX_{nullptr};
    QDoubleSpinBox* spinDY_{nullptr};
    QDoubleSpinBox* spinDZ_{nullptr};
    
    // Variable grid controls
    QSpinBox* spinVarNX_{nullptr};
    QSpinBox* spinVarNY_{nullptr};
    QSpinBox* spinVarNZ_{nullptr};
    QTableWidget* tableXSpacing_{nullptr};
    QTableWidget* tableYSpacing_{nullptr};
    QTableWidget* tableZSpacing_{nullptr};
    QPushButton* btnGenerateX_{nullptr};
    QPushButton* btnGenerateY_{nullptr};
    QPushButton* btnGenerateZ_{nullptr};
    
    // From file controls
    QLineEdit* editFilePath_{nullptr};
    QPushButton* btnBrowseFile_{nullptr};
    QLabel* lblFileInfo_{nullptr};
    
    // Origin controls (shared across tabs)
    QDoubleSpinBox* spinOriginX_{nullptr};
    QDoubleSpinBox* spinOriginY_{nullptr};
    QDoubleSpinBox* spinOriginZ_{nullptr};
    
    // Common controls
    QPushButton* btnOK_{nullptr};
    QPushButton* btnCancel_{nullptr};
    QLabel* lblSummary_{nullptr};
    
    // State
    GridType gridType_{Uniform};
    std::vector<double> xSpacing_;
    std::vector<double> ySpacing_;
    std::vector<double> zSpacing_;
};
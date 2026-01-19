#pragma once

#include <QMainWindow>
#include <QString>
#include "Types.h"
#include "PropertyLegendDialog.h"

namespace Model {
class MaterialDefinition;
}


// Forward declarations
class QAction;
class VTKView;
class GridPanel;
class MaterialsPanel;
class BCManagerPanel;
class ViewPanel;
class LegendPanel;
class InfoPanel;
class SettingsPanel;
class InitialConditionPanel;
class WellPanel;
class StressPanel;
class HardDataPanel;
class ControlPanel;
class QComboBox;

class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;

protected:
  void closeEvent(QCloseEvent* event) override;

private slots:
  // File operations
  void onNewProject();
  void onOpenProject();
  void onSaveProject();
  void onSaveAsProject();
  void onOpenRecentFile();

  // Edit operations
  void onEditBoundary();
  void onEditWell();
  void onEditPump();
  void onEditMonitoring();
  void onEditObservation();
  void onEditHardData();
  void onEditGroup();
  void onEditMaterials();

  // View operations
  void onResetView();
  void onToggleWireframe(bool enabled);
  void onToggleEdges(bool enabled);
  void onSetView(ViewDirection direction);

  // Theme
  void onThemeDefault();
  void onThemeDark();
  void onThemeBlue();

  // Analysis
  void onRunSimulation();


  // Results
  void onStatePlot();
  void onPropertyPlot();
  void onStateContourPlot();
  void onConductivityPlot();
  void onStoragePlot();
  void onMeanPlot();
  void onOtherPlot();
  void onHeadPlot();
  void onDrawdownPlot();
  void onScatterPlot();
  void onIterationPlot();

  // Help
  void onTecplotDirectory();
  void onUserGuide();
  void onCurrentStressChanged(int stressId);
  void onSaveView();
  void onLoadView();
  void updateMaterialComboBox();
  void updateMaterialLegend();

  void onViewModeChanged(QAction* action);
  void onPropertySelectionChanged(int index);
  void showPropertyLegendDialog();

 private:
  void createMenus();
  void createToolbar();
  void createStatusBar();
  void createLayout();
  void readSettings();
  void writeSettings();
  void applyTheme(const QString& themeName);

  // File operations helpers
  QString addExtension(const QString& fileName, const QString& nameFilter);
  bool loadFile(const QString& fileName);
  bool saveFile(const QString& fileName);
  void setCurrentFile(const QString& fileName);
  void updateRecentFileActions();
  QString strippedName(const QString& fullFileName);
  bool checkDirty();
  void updateMenuState();
  void updateSaveState();
  void updateBCLegend();
  void updateBCComboBox();
  void setDirty(bool dirty);

  // UI Components
  VTKView* vtkView_{nullptr};
  GridPanel* gridPanel_{nullptr};
  MaterialsPanel* materialsPanel_{nullptr};
  BCManagerPanel* bcPanel_{nullptr};
  ViewPanel* viewPanel_{nullptr};
  LegendPanel* legendPanel_{nullptr};
  InfoPanel* infoPanel_{nullptr};
  SettingsPanel* settingsPanel_{nullptr};
  InitialConditionPanel* initialConditionPanel_{nullptr};
  StressPanel* stressPanel_{nullptr};
  HardDataPanel* hardDataPanel_{nullptr};
  ControlPanel* controlPanel_{nullptr};

  // Quick assignment combos
  QComboBox* materialCombo_{nullptr};
  QComboBox* bcCombo_{nullptr};

  // Actions
  QAction* actSave_{nullptr};
  QAction* actSaveAs_{nullptr};
  QAction* actRun_{nullptr};
  QAction* actUndo_{nullptr};  // ADD
  QAction* actRedo_{nullptr};  // ADD
  QAction* actThemeDefault_{nullptr};
  QAction* actThemeDark_{nullptr};
  QAction* actThemeBlue_{nullptr};

  // Recent files
  static constexpr int MaxRecentFiles = 5;
  QAction* recentFileActs_[MaxRecentFiles]{nullptr};
  QAction* separatorAct_{nullptr};

  // Current state
  QString currentTheme_{"default"};
  QString currentFile_;
  QString tecPlotDir_;
  bool isDirty_{false};
  bool applyToAllLayers_ = false;

  QString simulationDirectory_; // Store last used simulation directory

  QComboBox* propertyCombo_{nullptr};  // NEW: Property selection dropdown
  PropertyLegendDialog* propertyLegendDialog_{nullptr};

  void showNewGridDialog();
  void createUniformGrid(int nx, int ny, int nz, double dx, double dy, double dz);
  void loadStyleSheet(const QString& resourcePath);
  void updateWellLegendCounts();

  // Helper method
  bool selectSimulationDirectory();
  void generateSimulationFiles();
};
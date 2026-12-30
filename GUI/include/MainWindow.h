#pragma once

#include <QMainWindow>
#include <QString>
#include "Types.h"
#include "PropertyLegendDialog.h"
#include "ProjectRefreshNotifier.h"
#include "TecplotLauncher.h"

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
class QTabWidget;
class QScrollArea;
struct ProjectViewState;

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
  void openProjectFile(const QString& fileName);
  // Where file dialogs start: the open project's folder, else the working directory.
  QString projectFolder() const;
  void onSaveProject();
  void onSaveAsProject();
  void onOpenRecentFile();

  // View operations

  // Theme
  void onThemeDefault();
  void onThemeDark();
  void onThemeBlue();

  // Analysis
  void onRunSimulation();


  // Help
  void onTecplotDirectory();
  void onCurrentStressChanged(int stressId) const;
  void showCurrentStress() const; // legend well counts and the status message, without redrawing the viewport
  void onSaveView();
  void onLoadView();
  void updateMaterialComboBox() const;
  void updateMaterialLegend() const;

  void onViewModeChanged(QAction* action) const;
  void onPropertySelectionChanged(int index) const;
  void rebuildPropertyCombo();
  void refreshSettingsConsumers(); // everything that follows ModelSettings; used after a Settings edit and a project open
  void showPropertyLegendDialog();

private:
  void createMenus();
  void createToolbar();
  void createStatusBar();
  void createLayout();
  QTabWidget* createLeftTabs();
  QScrollArea* createRightDock();
  void connectVTKSignals();
  void connectViewPanelSignals();
  void connectModelSignals();
  void readSettings();
  void updateSidebarMinimumSize();
  void writeSettings() const;
  void applyTheme(const QString& themeName);
  void tintToolbarIcons(bool light);

  // File operations helpers
  static QString addExtension(const QString& fileName, const QString& nameFilter);
  bool loadFile(const QString& fileName);
  bool saveFile(const QString& fileName);
  void setCurrentFile(const QString& fileName);
  void updateRecentFileActions() const;
  static QString strippedName(const QString& fullFileName);
  bool checkDirty();
  void refreshWells() const; // legend well counts and the 3D wells, after any stress or well change
  void onProjectReplaced(); // load, new Project and grid replacement: coordinate the viewport and panel refresh
  void updateMenuState() const;
  void updateSaveState() const;
  void updateBCLegend() const;
  void updateBCComboBox() const;
  void updateAssignBCState() const;  // Assign BC is enabled only when a real BC is chosen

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
  QScrollArea* rightScrollArea_{nullptr};
  ProjectRefreshNotifier projectRefreshNotifier_{this};

  // Quick assignment combos
  QComboBox* materialCombo_{nullptr};
  QComboBox* bcCombo_{nullptr};
  QPushButton* btnAssignBC_{nullptr};  // enabled only when a real BC is chosen in bcCombo_

  // Actions
  QAction* actSave_{nullptr};
  QAction* actSaveAs_{nullptr};
  QAction* actRun_{nullptr};
  QAction* actPropertyView_{nullptr};
  QAction* actShowEdges_{nullptr};
  QAction* actUndo_{nullptr}; // ADD
  QAction* actRedo_{nullptr}; // ADD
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
  TecplotLauncher tecplot_; // owns the Tecplot executable path and its QSettings key
  bool applyToAllLayers_ = false;

  QComboBox* propertyCombo_{nullptr}; // NEW: Property selection dropdown
  PropertyLegendDialog* propertyLegendDialog_{nullptr};

  void createUniformGrid(int nx, int ny, int nz, double dx, double dy, double dz);
};

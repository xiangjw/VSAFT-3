#include "MainWindow.h"
#include "ProjectManager.h"
#include "StressPanel.h"
#include "VTKView.h"
#include "LegendPanel.h"
#include "ViewPanel.h"  // ADD THIS LINE
#include "StressData.h"
#include "WellData.h"
#include "Stress.h"
#include "SimulationRunner.h"
#include "GridPanel.h"
#include "MaterialsPanel.h"
#include "BCManagerPanel.h"
#include "SettingsPanel.h"
#include "InitialConditionPanel.h"
#include "WellPanel.h"
#include "HardDataPanel.h"
#include "ControlPanel.h"
#include <QSettings>
#include <QCloseEvent>
#include <QMessageBox>
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <QApplication>
#include <QStyle>
#include <QStatusBar>
#include <QDataStream>
#include <QFileInfo>
#include <QDir>
#include <QComboBox>

MainWindow::~MainWindow() = default;

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    
    createMenus();
    createToolbar();
    createStatusBar();
    createLayout();
    createConnections();
    // INITIALIZE material combo box and legend with default materials
    updateMaterialComboBox();
    updateMaterialLegend();
    
    readSettings();
    updateMenuState();
    updateSaveState();
    updateRecentFileActions();
    setCurrentFile(QString());
}

void MainWindow::setProgramInfo() {
    QCoreApplication::setOrganizationName("Dr. Yeh");
    QCoreApplication::setOrganizationDomain("HWR-University of Arizona");
    QCoreApplication::setApplicationName("VSAFT3");
}

void MainWindow::readSettings() {
    QSettings settings(QCoreApplication::organizationName(), 
                      QCoreApplication::applicationName());
    
    // Restore window geometry
    settings.beginGroup("Geometry");
    resize(settings.value("Window Size", QSize(1920, 1080)).toSize());
    move(settings.value("Window Position", QPoint(200, 200)).toPoint());
    bool isMax = settings.value("Window Maximized", false).toBool();
    settings.endGroup();
    
    if (isMax) {
        setWindowState(Qt::WindowActive | Qt::WindowMaximized);
    }
    
    // Restore last project - don't auto-load, just remember the path
    settings.beginGroup("Project");
    // currentFile_ = settings.value("last project", QString()).toString();
    settings.endGroup();
    
    // Restore TecPlot directory
    settings.beginGroup("TecPlot");
    tecPlotDir_ = settings.value("TecPlot Directory", QString()).toString();
    settings.endGroup();
    
    // Restore and apply theme
    settings.beginGroup("Theme");
    QString savedTheme = settings.value("current theme", "default").toString();
    settings.endGroup();
    
    // Apply the saved theme
    applyTheme(savedTheme);
    
    // Update theme menu checkmarks
    if (actThemeDefault_) actThemeDefault_->setChecked(savedTheme == "default");
    if (actThemeDark_) actThemeDark_->setChecked(savedTheme == "dark");
    if (actThemeBlue_) actThemeBlue_->setChecked(savedTheme == "blue");
    
    // Update recent files menu
    updateRecentFileActions();
    
    statusBar()->showMessage("Settings loaded", 2000);
}

void MainWindow::writeSettings() {
    QSettings settings(QCoreApplication::organizationName(), 
                      QCoreApplication::applicationName());
    
    // Save window geometry
    settings.beginGroup("Geometry");
    if (!isMinimized()) {
        QPoint p = pos();
        if (isMaximized()) {
            p = QPoint(std::max(0, p.x()), std::max(0, p.y()));
        }
        settings.setValue("Window Position", p);
        settings.setValue("Window Size", size());
        settings.setValue("Window Maximized", isMaximized());
    }
    settings.endGroup();
    
    // Save last project
    settings.beginGroup("Project");
    settings.setValue("last project", currentFile_);
    settings.endGroup();
    
    // Save TecPlot directory
    settings.beginGroup("TecPlot");
    settings.setValue("TecPlot Directory", tecPlotDir_);
    settings.endGroup();
    
    // Save current theme
    settings.beginGroup("Theme");
    settings.setValue("current theme", currentTheme_);
    settings.endGroup();
    
    settings.sync();
}

bool MainWindow::checkDirty() {
    if (!isDirty_) {
        return true;
    }
    
    QMessageBox::StandardButton reply = QMessageBox::warning(
        this, 
        "VSAFT3",
        "The project has been modified.\nDo you want to save your changes?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
    );
    
    switch (reply) {
    case QMessageBox::Save:
        onSaveProject();
        return !isDirty_;  // Return true if save succeeded
    case QMessageBox::Cancel:
        return false;
    default:
        return true;
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (checkDirty()) {
        writeSettings();
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::setDirty(bool dirty) {
    if (isDirty_ != dirty) {
        isDirty_ = dirty;
        updateMenuState();
    }
}

void MainWindow::updateMenuState() {
    if (actSave_) {
        actSave_->setEnabled(isDirty_ && !currentFile_.isEmpty());
    }
}

void MainWindow::updateSaveState() {
    // Enable Save As and Run if we have a grid
    auto& gridData = Module::ProjectManager::instance().gridData();
    bool hasGrid = gridData.nx() > 0 && gridData.ny() > 0 && gridData.nz() > 0;
    
    if (actSaveAs_) {
        actSaveAs_->setEnabled(hasGrid);
    }
    
    if (actRun_) {
        actRun_->setEnabled(hasGrid);
    }
}

void MainWindow::setCurrentFile(const QString& fileName) {
    currentFile_ = fileName.trimmed();
    
    // Update window title
    QString title = "VSAFT3";
    if (!currentFile_.isEmpty()) {
        title += " - " + strippedName(currentFile_);
    } else {
        title += " - untitled";
    }
    setWindowTitle(title);
    
    // Update recent files list if we have a file
    if (!currentFile_.isEmpty()) {
        QSettings settings(QCoreApplication::organizationName(), 
                          QCoreApplication::applicationName());
        settings.beginGroup("Files");
        QStringList files = settings.value("recentFileList").toStringList();
        files.removeAll(currentFile_);
        files.prepend(currentFile_);
        while (files.size() > MaxRecentFiles) {
            files.removeLast();
        }
        settings.setValue("recentFileList", files);
        settings.endGroup();
        
        updateRecentFileActions();
    }
    
    updateSaveState();
}

void MainWindow::updateRecentFileActions() {
    QSettings settings(QCoreApplication::organizationName(), 
                      QCoreApplication::applicationName());
    settings.beginGroup("Files");
    QStringList files = settings.value("recentFileList").toStringList();
    settings.endGroup();
    
    int numRecentFiles = qMin(files.size(), static_cast<int>(MaxRecentFiles));
    
    for (int i = 0; i < numRecentFiles; ++i) {
        QString text = tr("&%1 %2").arg(i + 1).arg(strippedName(files[i]));
        recentFileActs_[i]->setText(text);
        recentFileActs_[i]->setData(files[i]);
        recentFileActs_[i]->setVisible(true);
    }
    
    for (int j = numRecentFiles; j < MaxRecentFiles; ++j) {
        recentFileActs_[j]->setVisible(false);
    }
    
    if (separatorAct_) {
        separatorAct_->setVisible(numRecentFiles > 0);
    }
}

QString MainWindow::strippedName(const QString& fullFileName) {
    return QFileInfo(fullFileName).fileName();
}

QString MainWindow::addExtension(const QString& fileName, const QString& nameFilter) {
    QFileInfo info(fileName);
    if (info.exists()) {
        return fileName;
    }
    
    if (info.fileName().indexOf('.') >= 0) {
        return fileName;
    }
    
    // Extract default extension from nameFilter
    // Example: "VSAFT Project (*.vsp)" -> "vsp"
    QString ext(nameFilter);
    int lp = ext.indexOf('(');
    if (lp >= 0) {
        ext = ext.mid(lp + 1);
        int rp = ext.indexOf(')');
        if (rp >= 0) {
            ext = ext.left(rp);
        }
    }
    
    ext = ext.split(" ", Qt::SkipEmptyParts).value(0);
    ext = ext.split(",", Qt::SkipEmptyParts).value(0);
    
    int per = ext.indexOf('.');
    if (per >= 0) {
        ext = ext.mid(per + 1);
    }
    
    // If ext contains wildcard, skip
    if (ext.indexOf('*') >= 0 || ext.indexOf('?') >= 0) {
        return fileName;
    }
    
    return fileName + "." + ext;
}

bool MainWindow::loadFile(const QString& fileName) {
    QString originalDir = QDir::currentPath();
    
    try {
        QFileInfo info(fileName);
        QDir::setCurrent(info.absolutePath());
        
        QFile file(info.fileName());
        if (!file.open(QFile::ReadOnly)) {
            QMessageBox::warning(this, "VSAFT3",
                QString("Failed to open file %1.\n%2")
                .arg(QDir::toNativeSeparators(fileName), file.errorString()));
            QDir::setCurrent(originalDir);
            return false;
        }
        
        QApplication::setOverrideCursor(Qt::WaitCursor);
        statusBar()->showMessage("Loading project...");
        
        QDataStream ds(&file);
        
        // Read and verify file format marker
        quint32 magic;
        ds >> magic;
        if (magic != 0x56534654) {  // "VSFT" in hex
            QApplication::restoreOverrideCursor();
            QMessageBox::warning(this, "VSAFT3",
                "Invalid file format. This is not a valid VSAFT3 project file.");
            file.close();
            QDir::setCurrent(originalDir);
            return false;
        }
        
        // Read version
        quint16 version;
        ds >> version;
        
        // TODO: Load project data from file using ProjectManager
        // Module::ProjectManager::instance().loadProject(fileName.toStdString());
        
        // For now, just load view settings
        if (vtkView_) {
            // vtkView_->loadView(ds);
        }
        
        int viewMode, minSection, maxSection;
        bool showLines, showEdges;
        ds >> viewMode >> minSection >> maxSection >> showLines >> showEdges;
        
        // Restore view settings (ViewPanel will emit signals that VTKView will handle)
        if (viewPanel_) {
            // ViewPanel doesn't have setters - it only has getters and emits signals
            // The view state will be restored when we reload the grid/visualization
            // For now, just update the layer range
            viewPanel_->updateLayerRange(maxSection);
        }
        
        // Apply view direction directly to VTKView
        if (vtkView_) {
            vtkView_->setView(static_cast<ViewDirection>(viewMode));
            vtkView_->onToggleCellBoundaries(showEdges);
            // TODO: Add grid lines toggle if VTKView supports it
        }
        QMap<int, bool> materialStates;
        QMap<int, bool> bcStates;
        QMap<QString, bool> wellStates;

        if (!ds.atEnd()) {
          ds >> materialStates >> bcStates >> wellStates;
        }
    
        file.close();
        // After loading, ensure first stress is selected
        auto& stressData = Module::ProjectManager::instance().stressData();

        if (stressData.getStressCount() > 0) {
          // Get first stress
          const auto& allStresses = stressData.getAllStresses();
          if (!allStresses.empty()) {
            int firstStressId = allStresses[0].id;
            stressData.setCurrentStress(firstStressId);

            // Notify UI
            onCurrentStressChanged(firstStressId);
          }
        }
    
        // Update UI panels
        if (gridPanel_) {
            gridPanel_->updateGridInfo();
        }
        if (legendPanel_ && !materialStates.isEmpty()) {
          legendPanel_->setMaterialVisibilityStates(materialStates);
          legendPanel_->setBCVisibilityStates(bcStates);
          legendPanel_->setWellTypeVisibilityStates(wellStates);
        }
        if (materialsPanel_) {
            // MaterialsPanel updates automatically through signals
            // Just trigger an update of material usage statistics
            auto& materialData = Module::ProjectManager::instance().materialData();
            auto cellAssignments = materialData.getAllCellAssignments();
            materialsPanel_->updateMaterialUsage(cellAssignments);
        }
        if (bcPanel_) {
          auto& bcData = Module::ProjectManager::instance().bcData();
          const Model::Stress* currentStress = stressData.getCurrentStress();
          bcPanel_->updateBCUsage(currentStress->nodeBCAssignments);
        }
        if (bcPanel_) {
            // FIXED: BCManagerPanel has refreshBCList() method, call it directly
            bcPanel_->refreshBCList();
        }
        
        // Refresh VTK view
        if (vtkView_) {
            vtkView_->updateGrid();
        }
        
        QApplication::restoreOverrideCursor();
        setDirty(false);
        statusBar()->showMessage("Project loaded", 2000);
        
        QDir::setCurrent(originalDir);
        return true;
    }
    catch (const std::exception& e) {
        QApplication::restoreOverrideCursor();
        QDir::setCurrent(originalDir);
        QMessageBox::critical(this, "Error Loading Project",
            QString("Failed to load project:\n%1").arg(e.what()));
        return false;
    }
}

bool MainWindow::saveFile(const QString& fileName) {
    QString originalDir = QDir::currentPath();
    
    try {
        QFileInfo info(fileName);
        QDir::setCurrent(info.absolutePath());
        
        QFile file(info.fileName());
        if (!file.open(QFile::WriteOnly)) {
            QDir::setCurrent(originalDir);
            QMessageBox::warning(this, "VSAFT3",
                tr("Cannot write file %1:\n%2.")
                .arg(QDir::toNativeSeparators(fileName), file.errorString()));
            return false;
        }
        
        QApplication::setOverrideCursor(Qt::WaitCursor);
        statusBar()->showMessage("Saving project...");
        
        QDataStream ds(&file);
        
        // Write file format marker
        quint32 magic = 0x56534654;  // "VSFT" in hex
        ds << magic;
        
        // Write version
        quint16 version = 1;
        ds << version;
        
        // TODO: Save project data using ProjectManager
        // Module::ProjectManager::instance().saveProject(fileName.toStdString());
        
        // For now, save view settings
        if (vtkView_) {
            // vtkView_->saveView(ds);
        }
        
        // Save additional view information
        int viewMode = 0;  // Get from viewPanel
        int minSection = 1;
        int maxSection = 10;
        bool showLines = true;
        bool showEdges = true;
        
        if (viewPanel_) {
            // viewMode = static_cast<int>(viewPanel_->getViewDirection());
            minSection = viewPanel_->getMinLayer();
            maxSection = viewPanel_->getMaxLayer();
            // showLines = viewPanel_->getShowGridLines();
            // showEdges = viewPanel_->getShowEdges();
        }
        
        ds << viewMode << minSection << maxSection << showLines << showEdges;
        if (legendPanel_) {
          ds << legendPanel_->getMaterialVisibilityStates();
          ds << legendPanel_->getBCVisibilityStates();
          ds << legendPanel_->getWellTypeVisibilityStates();
        } else {
          ds << QMap<int, bool>() << QMap<int, bool>() << QMap<QString, bool>();
        }

        file.close();
        
        QApplication::restoreOverrideCursor();
        statusBar()->showMessage("Project saved", 2000);
        
        QDir::setCurrent(originalDir);
        return true;
    }
    catch (const std::exception& e) {
        QApplication::restoreOverrideCursor();
        QDir::setCurrent(originalDir);
        QMessageBox::critical(this, "Error Saving Project",
            QString("Failed to save project:\n%1").arg(e.what()));
        return false;
    }
}

void MainWindow::applyTheme(const QString& themeName) {
    currentTheme_ = themeName;
    
    QString qssFile;
    if (themeName == "default") {
        qssFile = ":/styles/default.qss";
    } else if (themeName == "dark") {
        qssFile = ":/styles/dark.qss";
    } else if (themeName == "blue") {
        qssFile = ":/styles/blue.qss";
    }
    
    if (!qssFile.isEmpty()) {
        loadStyleSheet(qssFile);
    }
}

void MainWindow::loadStyleSheet(const QString& resourcePath) {
    QFile file(resourcePath);

    if (!file.exists()) {
        statusBar()->showMessage(QString("Theme file not found: %1 - Using default theme").arg(resourcePath), 3000);
        qApp->setStyleSheet("");
        return;
    }

    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        QMessageBox::warning(this, "Theme Error",
            QString("Could not load theme file: %1\n%2").arg(resourcePath, file.errorString()));
        statusBar()->showMessage("Failed to load theme - using default", 3000);
        qApp->setStyleSheet("");
        return;
    }

    QTextStream stream(&file);
    QString styleSheet = stream.readAll();
    file.close();

    qApp->setStyleSheet(styleSheet);

    if (qApp->style()) {
        qApp->style()->unpolish(qApp);
        qApp->style()->polish(qApp);
    }
}

void MainWindow::createConnections() {
  // Connect GridPanel signals
  if (gridPanel_ && vtkView_) {
    // Direct grid creation - VTKView builds the grid
    connect(gridPanel_, &GridPanel::signalCreateGrid, this, &MainWindow::createUniformGrid);

    // Spacing updates - goes through GridData, then update VTKView
    connect(gridPanel_, &GridPanel::signalUpdateSpacing, this,
            [this](char direction, const std::vector<double>& spacing) {
              auto& gridData = Module::ProjectManager::instance().gridData();

              // Update spacing in the model
              if (direction == 'X') {
                gridData.setXSpacing(spacing);
              } else if (direction == 'Y') {
                gridData.setYSpacing(spacing);
              } else if (direction == 'Z') {
                gridData.setZSpacing(spacing);
              }

              // Refresh the visualization
              vtkView_->updateGrid();
              setDirty(true);
            });
    if (materialsPanel_ && vtkView_) {
      connect(materialsPanel_, &MaterialsPanel::signalMaterialsModified, this, [this]() { updateMaterialLegend(); });
      if (legendPanel_ && vtkView_) {
        // Material visibility
        connect(legendPanel_, &LegendPanel::materialVisibilityChanged, vtkView_, &VTKView::setMaterialVisible);

        // BC visibility
        connect(legendPanel_, &LegendPanel::boundaryVisibilityChanged, vtkView_, &VTKView::setBoundaryConditionVisible);

        // Well visibility (individual wells)
        connect(legendPanel_, &LegendPanel::wellVisibilityChanged, vtkView_, &VTKView::setWellVisible);

        // ✅ ADD: Well type visibility (Pumping, Monitoring, Both, NotAssigned)
        connect(legendPanel_, &LegendPanel::wellTypeVisibilityChanged, vtkView_, &VTKView::setWellTypeVisible);
      }

      // Layer refinement - goes through GridData, then update VTKView
      connect(gridPanel_, &GridPanel::signalRefineLayer, this, [this](char direction, int layer, unsigned char level) {
        auto& gridData = Module::ProjectManager::instance().gridData();

        // Apply refinement to a single layer (startLayer = endLayer = layer)
        gridData.refineCellsInDirection(direction, layer, layer, level);

        // Refresh the visualization
        vtkView_->updateGrid();
        if (viewPanel_) {
          auto& gridData = Module::ProjectManager::instance().gridData();
          viewPanel_->updateLayerRange(gridData.nz());
        }
        if (initialConditionPanel_) {
          initialConditionPanel_->onGridChanged();
        }
        statusBar()->showMessage(
            QString("Grid loaded: %1x%2x%3").arg(gridData.nx()).arg(gridData.ny()).arg(gridData.nz()), 3000);
        setDirty(true);
      });
    }
    //ADD: Connect WellPanel signals
    if (controlPanel_ && vtkView_) {

      connect(controlPanel_, &ControlPanel::signalWellsChanged, vtkView_, &VTKView::updateWellsVisualization);

      connect(controlPanel_, &ControlPanel::signalWellsChanged, this, &MainWindow::updateWellLegendCounts);

      connect(controlPanel_, &ControlPanel::signalWellsChanged, this, [this]() { setDirty(true); });
    }

    if (bcPanel_ && legendPanel_) {
      connect(bcPanel_, &BCManagerPanel::bcDataChanged, this, [this]() { updateBCLegend(); });
    }
    if (bcPanel_) {
      connect(bcPanel_, &BCManagerPanel::bcDataChanged, this, &MainWindow::updateBCComboBox);
    }
    // ✅ Connect to ProjectManager's signal
    auto& pm = Module::ProjectManager::instance();

    connect(&pm, &Module::ProjectManager::materialAssignmentsChanged, this, [this]() {
      if (materialsPanel_) {
        auto& materialData = Module::ProjectManager::instance().materialData();
        materialsPanel_->updateMaterialUsage(materialData.getAllCellAssignments());
      }
      setDirty(true);
    });
    connect(&pm, &Module::ProjectManager::bcAssignmentsChanged, this, [this]() {
      if (bcPanel_) {
        auto& stressData = Module::ProjectManager::instance().stressData();
        const Model::Stress* currentStress = stressData.getCurrentStress();
        bcPanel_->updateBCUsage(currentStress->nodeBCAssignments);
      }
      setDirty(true);
    });
  }
}

  void MainWindow::onCurrentStressChanged(int stressId) {
    Q_UNUSED(stressId);

    // ✅ ADD THIS: Update BC node visualization when stress changes
    if (vtkView_) {
      vtkView_->onCurrentStressChanged();
    }

    // Update well counts in legend
    updateWellLegendCounts();

    // Update well visualization in VTK view
    if (vtkView_) {
      vtkView_->updateWellsVisualization();
    }

    // ✅ ADD THIS: Show current stress name in status bar
    auto& stressData = Module::ProjectManager::instance().stressData();
    const Model::Stress* currentStress = stressData.getCurrentStress();

    if (currentStress) {
      statusBar()->showMessage(QString("Current stress: %1").arg(QString::fromStdString(currentStress->name)), 3000);
    }
  }

  void MainWindow::updateWellLegendCounts() {
    auto& wellData = Module::ProjectManager::instance().wellData();
    auto& stressData = Module::ProjectManager::instance().stressData();

    const auto& allWells = wellData.getAllWells();
    const Model::Stress* currentStress = stressData.getCurrentStress();

    int notAssigned = 0;     // ✅ Wells NOT in stress OR inactive
    int pumpingOnly = 0;     // ✅ Active + pumping only
    int monitoringOnly = 0;  // ✅ Active + monitoring only
    int both = 0;            // ✅ Active + both pumping and monitoring

    if (!currentStress) {
      // NO STRESS SELECTED - all wells are "not assigned"
      notAssigned = static_cast<int>(allWells.size());
    } else {
      // Has active stress - count based on assignments
      for (const auto& well : allWells) {
        const auto* assignment = currentStress->getWellAssignment(well.id());

        // ✅ NOT ASSIGNED if:
        // 1. Well not in stress's wellAssignments map, OR
        // 2. Well is in map but NOT active (inactive = user keeping data for later)
        if (!assignment || !assignment->isActive()) {
          notAssigned++;
          continue;
        }

        // ✅ ASSIGNED = Well is ACTIVE AND has pumping/monitoring data
        bool hasPumping = assignment->hasPumping();
        bool hasMonitoring = assignment->isMonitoring();

        if (hasPumping && hasMonitoring) {
          both++;
        } else if (hasPumping) {
          pumpingOnly++;
        } else if (hasMonitoring) {
          monitoringOnly++;
        } else {
          // ✅ Edge case: Active but no pumping/monitoring data
          // Treat as "not assigned" (shouldn't happen in normal usage)
          notAssigned++;
        }
      }
    }

    if (legendPanel_) {
      legendPanel_->updateWellCounts(notAssigned, pumpingOnly, monitoringOnly, both);
    }
  }

  void MainWindow::updateMaterialComboBox() {
    if (!materialCombo_)
      return;

    // Save current selection
    int currentId = materialCombo_->currentData().toInt();

    // Clear and repopulate
    materialCombo_->clear();

    auto& materialData = Module::ProjectManager::instance().materialData();
    const auto& materials = materialData.getAllMaterials();

    // Add all materials including "Not_Used" (ID 0)
    for (const auto& mat : materials) {
      // Create colored icon for the combo box
      QPixmap pixmap(16, 16);
      pixmap.fill(mat.color());
      QIcon icon(pixmap);

      // Add material to combo box
      QString displayName = QString::fromStdString(mat.name());
      materialCombo_->addItem(icon, displayName, mat.id());
    }

    // FIXED: Set default to Material1 (ID=1) instead of Not_Used
    if (currentId == -1 || materialCombo_->findData(currentId) < 1) {
      // No valid previous selection - default to Material1 (ID=1)
      int material1Index = materialCombo_->findData(1);
      if (material1Index >= 0) {
        materialCombo_->setCurrentIndex(material1Index);
      } else if (materialCombo_->count() > 1) {
        materialCombo_->setCurrentIndex(1);  // Second item (skip Not_Used)
      }
    } else {
      // Restore previous selection
      int index = materialCombo_->findData(currentId);
      materialCombo_->setCurrentIndex(index);
    }
  }

  void MainWindow::updateMaterialLegend() {
    if (!legendPanel_)
      return;

    auto& materialData = Module::ProjectManager::instance().materialData();
    legendPanel_->setMaterials(materialData.getAllMaterials());
  }

  //Helper method to update BC legend
  void MainWindow::updateBCLegend() {
    if (!legendPanel_)
      return;

    auto& bcData = Module::ProjectManager::instance().bcData();
    legendPanel_->setBoundaryConditions(bcData.getAllBCs());
  }

  void MainWindow::updateBCComboBox() {
    if (!bcCombo_)
      return;

    // Save current selection
    int currentBCId = bcCombo_->currentData().toInt();

    // Block signals during update
    bcCombo_->blockSignals(true);

    // Clear and repopulate
    bcCombo_->clear();

    // Always add "(Remove BC)" option first
    bcCombo_->addItem("(Remove BC)", -1);
    bcCombo_->insertSeparator(1);

    // Add all BCs from ProjectManager
    auto& bcData = Module::ProjectManager::instance().bcData();
    const auto& allBCs = bcData.getAllBCs();

    for (const auto& bc : allBCs) {
      QString displayName = QString::fromStdString(bc.getName());

      // Get BC type for display
      QString typeStr = QString::fromStdString(Model::bcTypeToString(bc.getType()));
      QString fullName = QString("%1 (%2)").arg(displayName).arg(typeStr);

      bcCombo_->addItem(fullName, bc.getId());
    }

    // Restore selection if still valid
    int index = bcCombo_->findData(currentBCId);
    if (index >= 0) {
      bcCombo_->setCurrentIndex(index);
    } else {
      bcCombo_->setCurrentIndex(0);  // Default to "(Remove BC)"
    }

    bcCombo_->blockSignals(false);
  }


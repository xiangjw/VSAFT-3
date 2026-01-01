#include "MainWindow.h"
#include "ProjectManager.h"
#include "StressPanel.h"
#include "VTKView.h"
#include "LegendPanel.h"
#include "StressData.h"
#include "WellData.h"
#include "Stress.h"
#include "SimulationRunner.h"
#include <QSettings>
#include <QCloseEvent>
#include <QMessageBox>
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <QApplication>
#include <QStyle>
#include <QStatusBar>

MainWindow::~MainWindow() = default;

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Set application info for QSettings
    setProgramInfo();
    
    // Initialize with default material ONLY
    // Material ID 0 is reserved for "Not Used" but NOT in the materialDefs_ vector
    // It's handled specially in the visualization code
    
    MaterialDef defaultMat;
    defaultMat.id = 1;  // Start regular materials at ID 1
    defaultMat.name = "Material 1";
    defaultMat.color = QColor(51, 153, 204);  // Blue
    defaultMat.Kx = 1e-5;
    defaultMat.Ky = 1e-5;
    defaultMat.Kz = 1e-6;
    defaultMat.Ss = 1e-5;
    defaultMat.porosity = 0.3;
    materialDefs_.push_back(defaultMat);
    
    // Create UI (delegated to MainWindowUI.cpp)
    createMenus();
    createToolbar();
    createStatusBar();
    createLayout();
    createConnections();
    
    // Read settings and apply saved theme
    readSettings();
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
    
    // Restore last project
    settings.beginGroup("Project");
    currentFile_ = settings.value("last project", QString()).toString();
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
    actThemeDefault_->setChecked(savedTheme == "default");
    actThemeDark_->setChecked(savedTheme == "dark");
    actThemeBlue_->setChecked(savedTheme == "blue");
    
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

void MainWindow::closeEvent(QCloseEvent* event) {
    if (isDirty_) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, 
            "VSAFT3",
            "The project has been modified.\nDo you want to save your changes?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
        );
        
        if (reply == QMessageBox::Save) {
            onSaveProject();
            writeSettings();
            event->accept();
        } else if (reply == QMessageBox::Discard) {
            writeSettings();
            event->accept();
        } else {
            event->ignore();
            return;
        }
    } else {
        writeSettings();
        event->accept();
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
    // Update well visualization when stress changes
    if (stressPanel_) {
        connect(stressPanel_, &StressPanel::signalCurrentStressChanged,
                this, &MainWindow::onCurrentStressChanged);
    }
}

void MainWindow::onCurrentStressChanged(int stressId) {
    Q_UNUSED(stressId);
    
    // Update well counts in legend
    updateWellLegendCounts();
    
    // Update well visualization in VTK view
    if (vtkView_) {
        vtkView_->updateWellsVisualization();
    }
}

void MainWindow::updateWellLegendCounts() {
    auto& wellData = Module::ProjectManager::instance().wellData();
    auto& stressData = Module::ProjectManager::instance().stressData();
    
    const auto& allWells = wellData.getAllWells();
    const Model::Stress* currentStress = stressData.getCurrentStress();
    
    int notUsed = 0;
    int pumpingOnly = 0;
    int monitoringOnly = 0;
    int both = 0;
    
    if (!currentStress) {
        // NO STRESS SELECTED - all wells are "not used"
        notUsed = static_cast<int>(allWells.size());
    } else {
        // Has active stress - count based on assignments
        for (const auto& well : allWells) {
            const auto* assignment = currentStress->getWellAssignment(well.id);
            
            if (!assignment || !assignment->isActive()) {
                notUsed++;
            } else {
                bool pumping = assignment->isPumping;
                bool monitoring = assignment->isMonitoring;
                
                if (pumping && monitoring) {
                    both++;
                } else if (pumping) {
                    pumpingOnly++;
                } else if (monitoring) {
                    monitoringOnly++;
                }
            }
        }
    }
    
    if (legendPanel_) {
        legendPanel_->updateWellCounts(notUsed, pumpingOnly, monitoringOnly, both);
    }
}

void MainWindow::onOpenProject() {
    // ... existing code for opening project ...
    
    // After successful project load:
    if (actRun_) {
        actRun_->setEnabled(true);  // Enable run button
    }
}

void MainWindow::onNewProject() {
    // ... existing code for new project ...
    
    // After creating grid:
    if (actRun_) {
        actRun_->setEnabled(true);  // Enable run button
    }
}

void MainWindow::onRunSimulation() {
    if (!selectSimulationDirectory()) {
        return;
    }
    
    QApplication::setOverrideCursor(Qt::WaitCursor);
    statusBar()->showMessage("Generating simulation files...");
    
    try {
        generateSimulationFiles();
    }
    catch (const std::exception& e) {
        QApplication::restoreOverrideCursor();
        QMessageBox::critical(this, "Error", QString("Failed to generate files:\n%1").arg(e.what()));
        return;
    }
    
    QApplication::restoreOverrideCursor();
    
    // Create and show simulation runner
    auto* runner = new SimulationRunner(simulationDirectory_, this);
    
    connect(runner, &SimulationRunner::simulationCompleted,
            this, [this, runner](bool success) {
                if (success) {
                    QMessageBox::information(this, "Simulation Complete",
                        "Simulation completed successfully!\n\n"
                        "Results are available in:\n" + simulationDirectory_);
                    statusBar()->showMessage("Simulation completed", 5000);
                } else {
                    statusBar()->showMessage("Simulation failed or aborted", 5000);
                }
                runner->deleteLater();
            });
    
    runner->show();  // Use show() instead of exec() for non-modal dialog
}



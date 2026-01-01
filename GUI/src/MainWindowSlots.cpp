#include "MainWindow.h"
#include "GridDialog.h"
#include "ProjectManager.h"
#include "VTKView.h"
#include "LegendPanel.h"
#include "SimulationRunner.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QStatusBar>
#include <QProcess>
#include <QCoreApplication>
#include <QApplication>
#include <QSettings>

// ============ File Menu Slots ============

void MainWindow::onNewProject() {
    if (!checkDirty()) {
        return;
    }
    
    // Reset project state
    Module::ProjectManager::instance().newProject();
    setCurrentFile(QString());
    
    if (actRun_) {
        actRun_->setEnabled(false);
    }
    
    // Show new grid dialog
    showNewGridDialog();
}

void MainWindow::onOpenProject() {
    if (!checkDirty()) {
        return;
    }
    
    QString fileName = QFileDialog::getOpenFileName(
        this, 
        "Open Project", 
        currentFile_.isEmpty() ? QDir::currentPath() : QFileInfo(currentFile_).absolutePath(),
        "VSAFT Project (*.vsp);;VSAFT3 File (*.VS3);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty()) {
        if (loadFile(fileName)) {
            setCurrentFile(fileName);
            if (actRun_) {
                actRun_->setEnabled(true);
            }
        }
    }
}

void MainWindow::onSaveProject() {
    if (currentFile_.isEmpty()) {
        onSaveAsProject();
        return;
    }
    
    if (saveFile(currentFile_)) {
        setDirty(false);
        statusBar()->showMessage("Project saved", 2000);
    }
}

void MainWindow::onSaveAsProject() {
    QString selectedFilter;
    QString fileName = QFileDialog::getSaveFileName(
        this, 
        "Save Project As", 
        currentFile_.isEmpty() ? QDir::currentPath() : currentFile_,
        "VSAFT Project (*.vsp);;VSAFT3 File (*.VS3);;All Files (*.*)",
        &selectedFilter
    );
    
    if (!fileName.isEmpty()) {
        fileName = addExtension(fileName, selectedFilter);
        if (saveFile(fileName)) {
            setCurrentFile(fileName);
            setDirty(false);
            statusBar()->showMessage("Project saved as: " + fileName, 2000);
        }
    }
}

void MainWindow::onOpenRecentFile() {
    auto action = qobject_cast<QAction*>(sender());
    if (action) {
        if (!checkDirty()) {
            return;
        }
        
        QString fileName = action->data().toString();
        if (loadFile(fileName)) {
            setCurrentFile(fileName);
        }
    }
}

void MainWindow::showNewGridDialog() {
    GridDialog dialog(this);
    
    if (dialog.exec() == QDialog::Accepted) {
        if (dialog.getGridType() == GridDialog::Uniform) {
            bool success = Module::ProjectManager::instance().createNewGrid(
                dialog.getNX(), dialog.getNY(), dialog.getNZ(),
                dialog.getDX(), dialog.getDY(), dialog.getDZ()
            );
            
            if (success) {
                vtkView_->buildGrid(
                    dialog.getNX(), dialog.getNY(), dialog.getNZ(),
                    dialog.getDX(), dialog.getDY(), dialog.getDZ()
                );
                legendPanel_->setMaterials(materialDefs_);
                updateMenuState();
                updateSaveState();
                setDirty(true);
                statusBar()->showMessage("Grid created");
            } else {
                QMessageBox::warning(this, "Error", "Failed to create grid");
            }
        } else if (dialog.getGridType() == GridDialog::Variable) {
            QMessageBox::information(this, "Variable Grid",
                "Variable grid support coming soon!");
            return;
        }
    }
}

// ============ Edit Menu Slots ============

void MainWindow::onEditBoundary() {
    statusBar()->showMessage("Edit boundary conditions", 2000);
}

void MainWindow::onEditMaterials() {
    statusBar()->showMessage("Edit materials", 2000);
}

void MainWindow::onEditWell() {
    statusBar()->showMessage("Edit wells", 2000);
}

void MainWindow::onEditPump() {
    statusBar()->showMessage("Edit pumping/injection", 2000);
}

void MainWindow::onEditMonitoring() {
    statusBar()->showMessage("Edit monitoring points", 2000);
}

void MainWindow::onEditObservation() {
    statusBar()->showMessage("Edit observation points", 2000);
}

void MainWindow::onEditHardData() {
    statusBar()->showMessage("Edit hard data", 2000);
}

void MainWindow::onEditGroup() {
    statusBar()->showMessage("Edit group definition", 2000);
}

// ============ View Menu Slots ============

void MainWindow::onResetView() {
    vtkView_->resetCamera();
    statusBar()->showMessage("Camera reset");
}

void MainWindow::onToggleWireframe(bool enabled) {
    statusBar()->showMessage(enabled ? "Wireframe enabled" : "Wireframe disabled", 2000);
}

void MainWindow::onToggleEdges(bool enabled) {
    if (vtkView_) {
        vtkView_->onToggleCellBoundaries(enabled);
        statusBar()->showMessage(enabled ? "Edges shown" : "Edges hidden", 2000);
    }
}

void MainWindow::onSetView(ViewDirection direction) {
    const char* viewNames[] = {"Top", "Bottom", "Front", "Back", "Left", "Right"};
    statusBar()->showMessage(QString("View set to: %1").arg(viewNames[static_cast<int>(direction)]), 2000);
}

// ============ Theme Menu Slots ============

void MainWindow::onThemeDefault() {
    applyTheme("default");
    actThemeDefault_->setChecked(true);
    actThemeDark_->setChecked(false);
    actThemeBlue_->setChecked(false);
    writeSettings();
    statusBar()->showMessage("Default theme applied", 2000);
}

void MainWindow::onThemeDark() {
    applyTheme("dark");
    writeSettings();
    statusBar()->showMessage("Dark theme applied", 2000);
}

void MainWindow::onThemeBlue() {
    applyTheme("blue");
    writeSettings();
    statusBar()->showMessage("Blue theme applied", 2000);
}

// ============ Analysis Menu Slots ============

void MainWindow::onRunSimulation() {
    // Step 1: Select simulation directory
    if (!selectSimulationDirectory()) {
        return;
    }
    
    // Step 2: Generate simulation input files
    QApplication::setOverrideCursor(Qt::WaitCursor);
    statusBar()->showMessage("Generating simulation files...");
    
    try {
        generateSimulationFiles();
    }
    catch (const std::exception& e) {
        QApplication::restoreOverrideCursor();
        QMessageBox::critical(this, "Error Generating Files",
            QString("Failed to create simulation input files:\n%1").arg(e.what()));
        statusBar()->showMessage("Simulation cancelled", 3000);
        return;
    }
    
    QApplication::restoreOverrideCursor();
    statusBar()->showMessage("Simulation files generated", 2000);
    
    // Step 3: Launch SimulationRunner dialog
    SimulationRunner runner(simulationDirectory_, this);
    
    connect(&runner, &SimulationRunner::simulationCompleted,
            this, [this](bool success) {
                if (success) {
                    statusBar()->showMessage("Simulation completed successfully!", 5000);
                } else {
                    statusBar()->showMessage("Simulation failed or was aborted", 5000);
                }
            });
    
    runner.exec();
}

bool MainWindow::selectSimulationDirectory() {
    QString initialDir = simulationDirectory_.isEmpty() ? 
                        QDir::currentPath() : simulationDirectory_;
    
    QString dir = QFileDialog::getExistingDirectory(
        this,
        "Select Simulation Directory",
        initialDir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (dir.isEmpty()) {
        statusBar()->showMessage("Simulation cancelled", 2000);
        return false;
    }
    
    simulationDirectory_ = dir;
    return true;
}

void MainWindow::generateSimulationFiles() {
    // TODO: Implement data export based on your Model/Module classes
    // This needs to create the input files that SLE3D expects
    
    // Save current directory
    QString originalDir = QDir::currentPath();
    
    // Change to simulation directory
    if (!QDir::setCurrent(simulationDirectory_)) {
        throw std::runtime_error("Cannot change to simulation directory");
    }
    
    try {
        // Example: Export grid data
        // auto& gridData = Module::ProjectManager::instance().gridData();
        // gridData.exportToFile("grid.dat");
        
        // Example: Export boundary conditions
        // auto& bcData = Module::ProjectManager::instance().boundaryConditionData();
        // bcData.exportToFile("bc.dat");
        
        // Example: Export material properties
        // auto& matData = Module::ProjectManager::instance().materialData();
        // matData.exportToFile("materials.dat");
        
        // Example: Write control file
        // writeControlFile("vsaft3.con");
        
        statusBar()->showMessage("Input files created in: " + simulationDirectory_, 3000);
    }
    catch (...) {
        // Restore directory before rethrowing
        QDir::setCurrent(originalDir);
        throw;
    }
    
    // Restore original directory
    QDir::setCurrent(originalDir);
}

// ============ Result Menu Slots - Forward ============

void MainWindow::onStatePlot() {
    QString fileName = QFileDialog::getOpenFileName(
        this, 
        "Forward Observation Data File", 
        QDir::currentPath(),
        "Data Files (*.dat);;Text Files (*.txt);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty() && !tecPlotDir_.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << fileName << "FwdObs-Stress#.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

void MainWindow::onPropertyPlot() {
    if (tecPlotDir_.isEmpty()) {
        QMessageBox::warning(this, "Tecplot Not Configured", 
            "Please set the Tecplot directory first (Help > Tecplot Directory)");
        return;
    }
    
    QString simulationDir = QFileDialog::getExistingDirectory(
        this, 
        "Select Simulation Directory",
        QDir::currentPath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (!simulationDir.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << "\"" + simulationDir + "\\property.dat\" contour.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

void MainWindow::onStateContourPlot() {
    QString fileName = QFileDialog::getOpenFileName(
        this, 
        "Forward State Data File", 
        QDir::currentPath(),
        "Data Files (*.dat);;Text Files (*.txt);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty() && !tecPlotDir_.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << fileName << "contour.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

// ============ Result Menu Slots - Inverse ============

void MainWindow::onConductivityPlot() {
    if (tecPlotDir_.isEmpty()) {
        QMessageBox::warning(this, "Tecplot Not Configured", 
            "Please set the Tecplot directory first (Help > Tecplot Directory)");
        return;
    }
    
    QString simulationDir = QFileDialog::getExistingDirectory(
        this, 
        "Select Simulation Directory",
        QDir::currentPath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (!simulationDir.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << simulationDir + "\\conductivity.dat" << "contour.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

void MainWindow::onStoragePlot() {
    if (tecPlotDir_.isEmpty()) {
        QMessageBox::warning(this, "Tecplot Not Configured", 
            "Please set the Tecplot directory first (Help > Tecplot Directory)");
        return;
    }
    
    QString simulationDir = QFileDialog::getExistingDirectory(
        this, 
        "Select Simulation Directory",
        QDir::currentPath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (!simulationDir.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << simulationDir + "\\storage.dat" << "contour.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

void MainWindow::onMeanPlot() {
    if (tecPlotDir_.isEmpty()) {
        QMessageBox::warning(this, "Tecplot Not Configured", 
            "Please set the Tecplot directory first (Help > Tecplot Directory)");
        return;
    }
    
    QString simulationDir = QFileDialog::getExistingDirectory(
        this, 
        "Select Simulation Directory",
        QDir::currentPath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (!simulationDir.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << simulationDir + "\\O-mean.dat" << "mean.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

void MainWindow::onOtherPlot() {
    QString fileName = QFileDialog::getOpenFileName(
        this, 
        "Estimate Data File", 
        QDir::currentPath(),
        "Data Files (*.dat);;Text Files (*.txt);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty() && !tecPlotDir_.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << fileName << "contour.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

void MainWindow::onHeadPlot() {
    if (tecPlotDir_.isEmpty()) {
        QMessageBox::warning(this, "Tecplot Not Configured", 
            "Please set the Tecplot directory first (Help > Tecplot Directory)");
        return;
    }
    
    QString simulationDir = QFileDialog::getExistingDirectory(
        this, 
        "Select Simulation Directory",
        QDir::currentPath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (!simulationDir.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << simulationDir + "\\O-scatterplot_head.dat" << "scatterplot.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

void MainWindow::onDrawdownPlot() {
    if (tecPlotDir_.isEmpty()) {
        QMessageBox::warning(this, "Tecplot Not Configured", 
            "Please set the Tecplot directory first (Help > Tecplot Directory)");
        return;
    }
    
    QString simulationDir = QFileDialog::getExistingDirectory(
        this, 
        "Select Simulation Directory",
        QDir::currentPath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (!simulationDir.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << simulationDir + "\\O-scatterplot_drawdown.dat" << "scatterplot.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

void MainWindow::onScatterPlot() {
    QString fileName = QFileDialog::getOpenFileName(
        this, 
        "Scatter Plot Data File", 
        QDir::currentPath(),
        "Data Files (*.dat);;Text Files (*.txt);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty() && !tecPlotDir_.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << fileName << "scatterplot.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

void MainWindow::onIterationPlot() {
    if (tecPlotDir_.isEmpty()) {
        QMessageBox::warning(this, "Tecplot Not Configured", 
            "Please set the Tecplot directory first (Help > Tecplot Directory)");
        return;
    }
    
    QString simulationDir = QFileDialog::getExistingDirectory(
        this, 
        "Select Simulation Directory",
        QDir::currentPath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (!simulationDir.isEmpty()) {
        auto process = new QProcess(this);
        process->setWorkingDirectory(QCoreApplication::applicationDirPath());
        QStringList arguments;
        arguments << simulationDir + "\\iteration.dat" << "criteria.mcr";
        process->start(tecPlotDir_, arguments);
    }
}

// ============ Help Menu Slots ============

void MainWindow::onTecplotDirectory() {
    QFileInfo checkFile(tecPlotDir_);
    QString dir = checkFile.absolutePath();
    
    QString fileName = QFileDialog::getOpenFileName(
        this, 
        "Tecplot Executable File Location", 
        dir, 
        "Executable Files (*.exe);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty()) {
        tecPlotDir_ = fileName.trimmed();
        writeSettings();
        statusBar()->showMessage("Tecplot directory updated", 2000);
    }
}

void MainWindow::onUserGuide() {
    statusBar()->showMessage("Opening user guide...", 2000);
}
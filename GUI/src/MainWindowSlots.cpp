#include "MainWindow.h"
#include "GridDialog.h"
#include "ProjectManager.h"
#include "VTKView.h"  // ADD THIS - needed for vtkView_ member access
#include "LegendPanel.h"  // ADD THIS - needed for legendPanel_ member access
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QStatusBar>  // ADD THIS - fixes the incomplete type error

// ============ File Menu Slots ============

void MainWindow::onNewProject() {
    if (isDirty_) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, 
            "VSAFT3",
            "The current project has unsaved changes.\nDo you want to save before creating a new project?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
        );
        
        if (reply == QMessageBox::Save) {
            onSaveProject();
        } else if (reply == QMessageBox::Cancel) {
            return;
        }
    }
    
    currentFile_.clear();
    isDirty_ = false;
    showNewGridDialog();
}

void MainWindow::onOpenProject() {
    if (isDirty_) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, 
            "VSAFT3",
            "The current project has unsaved changes.\nDo you want to save before opening another project?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
        );
        
        if (reply == QMessageBox::Save) {
            onSaveProject();
        } else if (reply == QMessageBox::Cancel) {
            return;
        }
    }
    
    QString fileName = QFileDialog::getOpenFileName(
        this, 
        "Open Project", 
        currentFile_.isEmpty() ? QDir::currentPath() : QFileInfo(currentFile_).absolutePath(),
        "VSAFT Project (*.vsp);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty()) {
        currentFile_ = fileName;
        isDirty_ = false;
        writeSettings();
        statusBar()->showMessage("Project opened: " + fileName, 2000);
    }
}

void MainWindow::onSaveProject() {
    if (currentFile_.isEmpty()) {
        onSaveAsProject();
        return;
    }
    
    isDirty_ = false;
    writeSettings();
    statusBar()->showMessage("Project saved", 2000);
}

void MainWindow::onSaveAsProject() {
    QString fileName = QFileDialog::getSaveFileName(
        this, 
        "Save Project As", 
        currentFile_.isEmpty() ? QDir::currentPath() : currentFile_,
        "VSAFT Project (*.vsp);;All Files (*.*)"
    );
    
    if (!fileName.isEmpty()) {
        currentFile_ = fileName;
        isDirty_ = false;
        writeSettings();
        statusBar()->showMessage("Project saved as: " + fileName, 2000);
    }
}

void MainWindow::showNewGridDialog() {
    GridDialog dialog(this);
    
    if (dialog.exec() == QDialog::Accepted) {
        if (dialog.getGridType() == GridDialog::Uniform) {
            vtkView_->buildGrid(
                dialog.getNX(), dialog.getNY(), dialog.getNZ(),
                dialog.getDX(), dialog.getDY(), dialog.getDZ()
            );
        } else if (dialog.getGridType() == GridDialog::Variable) {
            QMessageBox::information(this, "Variable Grid",
                "Variable grid support coming soon!");
            return;
        }
        
        legendPanel_->setMaterials(materialDefs_);
        actSave_->setEnabled(true);
        actSaveAs_->setEnabled(true);
        actRun_->setEnabled(true);
        statusBar()->showMessage("Grid created");
    }
}

// ============ Edit Menu Slots ============

void MainWindow::onEditBoundary() {
    statusBar()->showMessage("Edit boundary conditions", 2000);
}

void MainWindow::onEditMaterials() {
    statusBar()->showMessage("Edit materials", 2000);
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
    statusBar()->showMessage("Running simulation...", 2000);
}

void MainWindow::onSimulationSettings() {
    statusBar()->showMessage("Simulation settings", 2000);
}

// ============ Help Menu Slots ============

void MainWindow::onUserGuide() {
    statusBar()->showMessage("Opening user guide...", 2000);
}
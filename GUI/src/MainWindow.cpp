#include "MainWindow.h"
#include <QSettings>
#include <QCloseEvent>
#include <QMessageBox>
#include <QCoreApplication>
#include <QFile>  // ADD THIS - for QFile in loadStyleSheet
#include <QTextStream>  // ADD THIS - for QTextStream in loadStyleSheet
#include <QApplication>  // ADD THIS - for qApp in loadStyleSheet
#include <QStyle>  // ADD THIS - for style() in loadStyleSheet
#include <QStatusBar>  // ADD THIS - for statusBar() access

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Set application info for QSettings
    setProgramInfo();
    
    // Initialize with default material
    materialDefs_.push_back(MaterialDef{});
    
    // Create UI (delegated to MainWindowUI.cpp)
    createMenus();
    createToolbar();
    createStatusBar();
    createLayout();
    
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

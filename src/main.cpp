
#include <QApplication>
#include <QIcon>
#include "MainWindow.h"

int main(int argc, char *argv[]) {

QApplication app(argc, argv);

    // Set application/window icon from Qt resources (PNG)
    app.setWindowIcon(QIcon(":/icons/app_logo.png"));

    MainWindow w;
    w.setWindowIcon(QIcon(":/icons/app_logo.png")); // optional explicit set
    w.resize(1400, 900);
    w.show();
    return app.exec();

}

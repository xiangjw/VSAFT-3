
#include "AboutDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QIcon>
#include <QPixmap>
#include <QFrame>

#include <vtkVersion.h>   // for VTK version

AboutDialog::AboutDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("About");
    setModal(true);
    setMinimumSize(420, 320);

    auto* root = new QVBoxLayout(this);

    // Top: logo + title
    auto* topRow = new QHBoxLayout;
    logoLabel_ = new QLabel;
    // Optional: app logo from resources
    // Ensure you have icons/app_logo.png in your resources
    QPixmap logo(":/icons/app_logo.png");
    if (!logo.isNull()) {
        logoLabel_->setPixmap(logo.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    topRow->addWidget(logoLabel_);

    titleLabel_ = new QLabel("<b>Groundwater FEA (Student)</b>");
    titleLabel_->setStyleSheet("font-size: 16px;");
    topRow->addWidget(titleLabel_, 1, Qt::AlignLeft | Qt::AlignVCenter);
    root->addLayout(topRow);

    // Separator
    auto* sep = new QFrame;
    sep->setFrameShape(QFrame::HLine);
    sep->setFrameShadow(QFrame::Sunken);
    root->addWidget(sep);

    // Version & build info
    versionLabel_ = new QLabel;
    buildInfoLabel_ = new QLabel;
    descLabel_ = new QLabel;
    linksLabel_ = new QLabel;

    versionLabel_->setTextFormat(Qt::RichText);
    buildInfoLabel_->setTextFormat(Qt::RichText);
    descLabel_->setTextFormat(Qt::RichText);
    descLabel_->setWordWrap(true);
    linksLabel_->setTextFormat(Qt::RichText);
    linksLabel_->setOpenExternalLinks(true);

    root->addWidget(versionLabel_);
    root->addWidget(buildInfoLabel_);
    root->addWidget(descLabel_);
    root->addWidget(linksLabel_);
    root->addStretch();

    // OK button
    okButton_ = new QPushButton("OK");
    connect(okButton_, &QPushButton::clicked, this, &QDialog::accept);
    auto* btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(okButton_);
    root->addLayout(btnRow);

    populate();
}

void AboutDialog::setAppInfo(const QString& appName, const QString& appVersion) {
    appName_ = appName;
    appVersion_ = appVersion;
    titleLabel_->setText(QString("<b>%1</b>").arg(appName_));
    populate();
}

void AboutDialog::populate() {
    // Versions
    const QString qtVer = QString::fromLatin1(QT_VERSION_STR);
    const QString vtkVer = QString::fromLatin1(vtkVersion::GetVTKVersion());

    versionLabel_->setText(
        QString("Version: <b>%1</b><br/>Qt: <b>%2</b> — VTK: <b>%3</b>")
            .arg(appVersion_)
            .arg(qtVer)
            .arg(vtkVer)
    );

    buildInfoLabel_->setText(
        "Build target: <b>Windows / MSVC x64</b><br/>"
        "UI: <b>Qt6 Widgets</b> • 3D: <b>VTK QVTKOpenGLNativeWidget</b>"
    );

    descLabel_->setText(
        "This application provides an educational GUI for <b>groundwater finite element analysis</b> using "
        "linear hexahedral elements. It includes materials per cell (Kx/Ky/Kz, Ss), scalar visualization for "
        "<b>Head</b>, <b>BC Manager</b> (face/node picking, grouping), section planes (X/Y/Z), and Shift-append / "
        "Ctrl-remove selection behavior."
    );

    linksLabel_->setText(
        "Resources:<br/>"
        "• <a href=\"https://vtk.org/\">VTK</a> — Visualization Toolkit<br/>"
        "• <a href=\"https://doc.qt.io/qt-6/\">Qt 6 Documentation</a>"
    );
}

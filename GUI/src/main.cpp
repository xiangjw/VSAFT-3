#include <QApplication>
#include <QDesktopServices>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QPushButton>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QVersionNumber>
#include "version.h"
#include <QStyleFactory>
#include <QSplashScreen>
#include <QTimer>
#include <QPixmap>
#include <QPainter>
#include <QFont>
#include <QLinearGradient>
#include <QIcon>
#include "MainWindow.h"
#include "SolverRunner.h"
#include <QThread>
#include <QDir>
#include <QFile>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vtkNew.h>
#include <vtkOutputWindow.h>

static void checkForUpdate(QWidget& window, QNetworkAccessManager& network) {
  QNetworkRequest request(QUrl(QStringLiteral("https://api.github.com/repos/xiangjw/VSAFT-3/releases/latest")));
  request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("DesktopUpdateCheck"));
  request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
  request.setTransferTimeout(5000);
  auto* reply = network.get(request);
  QObject::connect(reply, &QNetworkReply::finished, &window, [&window, reply] {
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError ||
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200 || !window.isVisible())
      return;
    const auto release = QJsonDocument::fromJson(reply->readAll()).object();
    const auto tag = release.value(QStringLiteral("tag_name")).toString();
    static const QRegularExpression installerTag(QStringLiteral(R"(\Ainstaller-v([0-9]+\.[0-9]+\.[0-9]+)\z)"));
    const auto versionText = installerTag.match(tag).captured(1);
    const auto latest = QVersionNumber::fromString(versionText);
    if (latest.isNull() || latest <= QVersionNumber::fromString(QStringLiteral(VSAFT3_VERSION_STRING)))
      return;

    // ponytail: the browser handles downloads; the app never runs an installer.
    QMessageBox notice(QMessageBox::Warning, QObject::tr("VSAFT3 update available"),
                       QObject::tr("VSAFT3 %1 is available. Open the release page to download the installer?")
                           .arg(versionText),
                       QMessageBox::NoButton, &window);
    auto* update = notice.addButton(QObject::tr("Update…"), QMessageBox::AcceptRole);
    notice.addButton(QObject::tr("Later"), QMessageBox::RejectRole);
    notice.exec();
    if (notice.clickedButton() == update &&
        !QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/xiangjw/VSAFT-3/releases/tag/") + tag)))
      QMessageBox::warning(&window, QObject::tr("VSAFT3 update"), QObject::tr("Could not open the release page."));
  });
}

int main(int argc, char* argv[]) {
  if ((argc == 3 || argc == 4) && std::strcmp(argv[1], "--simulation-worker") == 0) {
    QCoreApplication app(argc, argv);
    Sle3dDllRunner solver(app.arguments().at(2));
    auto report = [](const QString& text) {
      std::fprintf(stdout, "%s\n", text.toUtf8().constData());
      std::fflush(stdout);
    };
    bool success = false;
    auto worker = std::unique_ptr<QThread>(QThread::create([&] {
      success = solver.run(QDir::currentPath(), {report, report});
    }));
    worker->setStackSize(64 * 1024 * 1024);
    worker->start();
    worker->wait();
    if (success && app.arguments().size() == 4) {
      // A Fortran STOP may exit with zero before execution reaches this point.
      QFile confirmation(app.arguments().at(3));
      if (!confirmation.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        report(confirmation.errorString());
        return 1;
      }
    }
    return success ? 0 : 1;
  }
  QCoreApplication::setOrganizationName("Dr. Yeh");
  QCoreApplication::setOrganizationDomain("HWR-University of Arizona");
  QCoreApplication::setApplicationName("VSAFT3");
  QApplication app(argc, argv);

  // Replace vtkWin32OutputWindow (shows a GUI popup) with the base class that
  // writes to stderr, suppressing the popup for all VTK messages.
  vtkNew<vtkOutputWindow> vtkWin;
  vtkWin->SetDisplayMode(vtkOutputWindow::ALWAYS_STDERR);
  vtkOutputWindow::SetInstance(vtkWin);

  // Set Windows Vista style
  QApplication::setStyle(QStyleFactory::create("windowsvista"));

  // Set application icon
  app.setWindowIcon(QIcon(":/icons/app_logo.png"));

  // Create splash screen pixmap
  QPixmap splashPixmap(768, 480);
  splashPixmap.fill(Qt::transparent);

  QPainter painter(&splashPixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setRenderHint(QPainter::TextAntialiasing);

  // Try to load the water background image
  QImage backgroundImage(":/icons/water.png");

  if (!backgroundImage.isNull()) {
    // Draw the water background image (same as About dialog)
    painter.drawImage(splashPixmap.rect(), backgroundImage);
  } else {
    // Fallback: Create a nice water-like gradient background
    QLinearGradient gradient(0, 0, 0, splashPixmap.height());
    gradient.setColorAt(0.0, QColor(135, 206, 235)); // Sky blue
    gradient.setColorAt(0.5, QColor(100, 180, 220)); // Medium blue
    gradient.setColorAt(1.0, QColor(70, 130, 180)); // Steel blue
    painter.fillRect(splashPixmap.rect(), gradient);
  }

  // Define left margin for text alignment (matching old version)
  constexpr int leftMargin = 120;
  constexpr int textWidth = 400;

  // Draw application title with white outline and black fill
  painter.setFont(QFont("Arial", 28, QFont::Bold));

  // Draw white outline/shadow
  painter.setPen(QPen(Qt::white, 3));
  painter.drawText(QRect(leftMargin - 1, 79, textWidth, 50), Qt::AlignLeft | Qt::AlignVCenter, "VSAFT3");
  painter.drawText(QRect(leftMargin + 1, 79, textWidth, 50), Qt::AlignLeft | Qt::AlignVCenter, "VSAFT3");
  painter.drawText(QRect(leftMargin - 1, 81, textWidth, 50), Qt::AlignLeft | Qt::AlignVCenter, "VSAFT3");
  painter.drawText(QRect(leftMargin + 1, 81, textWidth, 50), Qt::AlignLeft | Qt::AlignVCenter, "VSAFT3");

  // Draw black text on top
  painter.setPen(QPen(Qt::black, 1));
  painter.drawText(QRect(leftMargin, 80, textWidth, 50), Qt::AlignLeft | Qt::AlignVCenter, "VSAFT3");

  // Draw subtitle - black text, left aligned
  painter.setFont(QFont("Arial", 14));
  painter.setPen(QPen(Qt::black, 1));
  painter.drawText(QRect(leftMargin, 130, textWidth, 30),
                   Qt::AlignLeft | Qt::AlignVCenter, "Groundwater Flow Analysis");

  // Draw loading message - black text, left aligned
  painter.setFont(QFont("Arial", 12, QFont::Normal));
  painter.setPen(QPen(Qt::black, 1));
  painter.drawText(QRect(leftMargin, 180, textWidth, 25),
                   Qt::AlignLeft | Qt::AlignVCenter, "Loading...");

  // Draw credits - black text, left aligned
  painter.setFont(QFont("Arial", 10));
  painter.setPen(QPen(Qt::black, 1));
  painter.drawText(QRect(leftMargin, 240, textWidth, 40),
                   Qt::AlignLeft | Qt::AlignTop,
                   "By T.-C. Jim Yeh and Colleagues");

  // Draw version info - black text, left aligned
  painter.setFont(QFont("Arial", 9));
  painter.setPen(QPen(Qt::black, 1));
  painter.drawText(QRect(leftMargin, 350, textWidth, 20),
                   Qt::AlignLeft | Qt::AlignVCenter, "Built with Qt 6 & VTK 9");

  painter.end();

  // Create and show splash screen
  QSplashScreen splash(splashPixmap, Qt::WindowStaysOnTopHint);
  splash.show();

  // Process events to ensure splash screen is visible
  app.processEvents();

  // Create main window (but don't show it yet)
  QNetworkAccessManager network;
  MainWindow w;

  // Show splash for 2 seconds, then show main window
  QTimer::singleShot(1000, [&] {
    splash.finish(&w); // Close splash screen
    w.show(); // Show main window
    if (QGuiApplication::platformName() != QStringLiteral("offscreen"))
      checkForUpdate(w, network);
  });

  return app.exec();
}

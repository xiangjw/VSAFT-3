#include "AboutDialog.h"
#include <QApplication>
#include <QDialogButtonBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPalette>
#include <QBrush>
#include <QImage>
#include <QPainter>

AboutDialog::AboutDialog(const QString& title, const QString& text, QWidget* parent) :
    QDialog(parent) {

    // Configure dialog properties
    setWindowTitle(title);
    setWindowModality(Qt::ApplicationModal);
    resize(1024, 640);
    setModal(true);
    setWindowFlags(Qt::Dialog | Qt::MSWindowsFixedSizeDialogHint);

    // Set background - try to load image, fallback to gradient
    QPalette palette = this->palette();
    QImage backgroundImage(":/icons/waer.png");
    
    QStringList possiblePaths = {
        ":/icons/water.png",    // Try this first (your resources.qrc has this)
        ":/icons/waer.png",     // Fallback
        ":/Resources/water.png" // Old path
    };
    
    bool imageLoaded = false;
    for (const QString& path : possiblePaths) {
        QImage img(path);
        if (!img.isNull()) {
            backgroundImage = img;
            imageLoaded = true;
            qDebug() << "Background image loaded successfully from" << path << ":" << backgroundImage.size();
            break;
        }
    }

    if (!imageLoaded) {
        qDebug() << "No background image could be loaded - using gradient fallback";
        // Create a nice water-like gradient background as fallback
        QLinearGradient gradient(0, 0, 0, height());
        gradient.setColorAt(0.0, QColor(135, 206, 235));   // Sky blue
        gradient.setColorAt(0.5, QColor(100, 180, 220));   // Medium blue
        gradient.setColorAt(1.0, QColor(70, 130, 180));    // Steel blue
        
        QPixmap pixmap(size());
        QPainter painter(&pixmap);
        painter.fillRect(pixmap.rect(), gradient);
        
        palette.setBrush(QPalette::Window, QBrush(pixmap));
    } else {
        // Scale image to fit dialog
        QPixmap scaledBg = QPixmap::fromImage(backgroundImage).scaled(
            size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        palette.setBrush(QPalette::Window, QBrush(scaledBg));
    }
    
    setPalette(palette);
    setAutoFillBackground(true);

    // Create button box
    auto* buttonbox = new QDialogButtonBox(this);
    buttonbox->setCenterButtons(true);
    buttonbox->setOrientation(Qt::Horizontal);
    buttonbox->setStandardButtons(QDialogButtonBox::Ok);

    // Create label for text content with semi-transparent white background
    auto* label = new QLabel(this);
    label->setText(text);
    label->setMinimumSize(300, 400);
    label->setMaximumSize(400, 550);
    label->setWordWrap(true);
    label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    label->setMargin(15);
    
    // Style the label with semi-transparent white background and dark text
    label->setStyleSheet(
        "QLabel { "
        "   background-color: rgba(255, 255, 255, 230); "
        "   color: #000000; "
        "   padding: 15px; "
        "   border-radius: 8px; "
        "   border: 2px solid rgba(255, 255, 255, 180); "
        "}"
    );

    // Style the button box
    buttonbox->setStyleSheet(
        "QDialogButtonBox QPushButton { "
        "   background-color: rgba(255, 255, 255, 200); "
        "   color: #000000; "
        "   padding: 8px 24px; "
        "   border-radius: 4px; "
        "   border: 1px solid #4682B4; "
        "   font-weight: bold; "
        "   min-width: 80px; "
        "} "
        "QDialogButtonBox QPushButton:hover { "
        "   background-color: rgba(255, 255, 255, 255); "
        "   border: 2px solid #4682B4; "
        "} "
        "QDialogButtonBox QPushButton:pressed { "
        "   background-color: rgba(200, 220, 240, 255); "
        "}"
    );

    // Create layout hierarchy
    auto* mainLayout = new QHBoxLayout(this);
    
    // Add left spacing
    mainLayout->addSpacing(620);

    // Right side layout for text and button
    auto* rightLayout = new QVBoxLayout();
    rightLayout->addStretch(2);
    rightLayout->addWidget(label);
    rightLayout->addSpacing(20);
    rightLayout->addWidget(buttonbox);
    rightLayout->addStretch(3);

    mainLayout->addLayout(rightLayout);
    mainLayout->addSpacing(20);

    // Connect button signal
    connect(buttonbox, &QDialogButtonBox::accepted, this, &QDialog::accept);
}

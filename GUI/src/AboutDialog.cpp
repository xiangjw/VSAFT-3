#include "AboutDialog.h"
#include "ThemeLoader.h"
#include <QApplication>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QPalette>
#include <QBrush>

AboutDialog::AboutDialog(const QString& title, const QString& text, QWidget* parent) :
  QDialog(parent) {

  // Configure dialog properties
  setWindowTitle(title);
  setWindowModality(Qt::ApplicationModal);
  resize(800, 520);
  setModal(true);

  // Create button box
  auto* buttonbox = new QDialogButtonBox(this);
  buttonbox->setCenterButtons(true);
  buttonbox->setOrientation(Qt::Horizontal);
  buttonbox->setStandardButtons(QDialogButtonBox::Ok);

  // Create label for text content with semi-transparent white background
  auto* label = new QLabel(this);
  label->setText(text);
  label->setMinimumSize(300, 320);
  label->setMaximumSize(380, 440);
  label->setWordWrap(true);
  label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
  label->setMargin(15);

  // Style the label with semi-transparent white background and dark text
  Theme::setRole(label, "about");

  // Style the button box
  Theme::setRole(buttonbox->button(QDialogButtonBox::Ok), "about");

  // Create layout hierarchy
  auto* mainLayout = new QHBoxLayout(this);

  // Add left spacing
  mainLayout->addSpacing(420);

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
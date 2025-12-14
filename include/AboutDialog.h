
#pragma once
#include <QDialog>

class QLabel;
class QPushButton;

class AboutDialog : public QDialog {
    Q_OBJECT
public:
    explicit AboutDialog(QWidget* parent = nullptr);

    // Optional: allow setting app name/version at runtime
    void setAppInfo(const QString& appName, const QString& appVersion);

private:
    QLabel* titleLabel_{};
    QLabel* logoLabel_{};
    QLabel* versionLabel_{};
    QLabel* buildInfoLabel_{};
    QLabel* descLabel_{};
    QLabel* linksLabel_{};
    QPushButton* okButton_{};

    QString appName_{"Groundwater FEA (Student)"};
    QString appVersion_{"v0.1.0"};
    void populate();
};

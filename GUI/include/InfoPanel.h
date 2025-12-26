#pragma once

#include <QWidget>

class QTextBrowser;

class InfoPanel : public QWidget {
    Q_OBJECT

public:
    explicit InfoPanel(QWidget* parent = nullptr);
    ~InfoPanel() override = default;

    void setInfo(const QString& html);
    void clearInfo();

private:
    QTextBrowser* browser_{nullptr};
};

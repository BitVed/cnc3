#ifndef WELCOME_WIDGET_H
#define WELCOME_WIDGET_H

#include <QWidget>

class QLabel;

class WelcomeWidget : public QWidget {
    Q_OBJECT

public:
    explicit WelcomeWidget(QWidget *parent = nullptr);

    void setConnectionStatus(const QString &message);
    void showVersions(const QString &mcu, const QString &fpga);

private:
    QLabel *connection;
    QLabel *mcuVersion;
    QLabel *fpgaVersion;
    void showAbout();
};

#endif

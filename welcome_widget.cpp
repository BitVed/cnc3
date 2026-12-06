#include "welcome_widget.h"
#include "main.h"

#include <QCoreApplication>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QVBoxLayout>

WelcomeWidget::WelcomeWidget(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    auto *title = new QLabel("<h1>" + QCoreApplication::translate("FormHome", "Welcome").toHtmlEscaped() + "</h1>");
    layout->addWidget(title);

    auto *group = new QGroupBox(tr("Machine overview"));
    auto *table = new QGridLayout(group);
    table->setColumnStretch(1, 1);
    int row = 0;
    auto addRow = [table, &row](const QString &name, const QString &value) {
        auto *label = new QLabel(name);
        auto *field = new QLabel(value);
        field->setTextFormat(Qt::PlainText);
        field->setWordWrap(true);
        label->setMargin(4);
        field->setMargin(4);
        table->addWidget(label, row, 0, Qt::AlignTop);
        table->addWidget(field, row++, 1);
        return field;
    };
#ifdef STONE
    addRow(tr("Machine"), QCoreApplication::translate("FormHome", "Meatec CNC Wire-cut machine") +
          " (" + QCoreApplication::translate("FormHome", "stone") + ")");
#else
    addRow(tr("Machine"), QCoreApplication::translate("FormHome", "Meatec CNC Wire-cut EDM machine"));
#endif
    addRow(tr("Application version"), APP_VER);
    addRow(tr("Build date"), QStringLiteral(__DATE__ " " __TIME__));

    auto *separator = new QFrame;
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    table->addWidget(separator, row++, 0, 1, 2);

    connection = addRow(tr("Controller connection"), QStringLiteral("—"));
    mcuVersion = addRow(tr("MCU firmware"), QStringLiteral("—"));
    fpgaVersion = addRow(tr("FPGA firmware"), QStringLiteral("—"));
    layout->addWidget(group);

    auto *about = new QLabel("<a href=\"#about\">" + QCoreApplication::translate("FormHome", "About").toHtmlEscaped() + "</a>");
    connect(about, &QLabel::linkActivated, this, &WelcomeWidget::showAbout);
    layout->addWidget(about, 0, Qt::AlignLeft);
    layout->addStretch();
}

void WelcomeWidget::setConnectionStatus(const QString &message) {
    connection->setText(message);
    mcuVersion->setText(QStringLiteral("—"));
    fpgaVersion->setText(QStringLiteral("—"));
}

void WelcomeWidget::showVersions(const QString &mcu, const QString &fpga) {
    connection->setText(tr("Connected"));
    mcuVersion->setText(mcu);
    fpgaVersion->setText(fpga);
}

void WelcomeWidget::showAbout() {
#ifdef STONE
    const QString CNC_PROGRAM_TYPE = " (" + QCoreApplication::translate("FormHome", "stone edition") + ")";
#else
    const QString CNC_PROGRAM_TYPE = "";
#endif

    const QString PROGRAM_NAME =    QCoreApplication::translate("FormHome", "Desktop app ver.") + " " + APP_VER + CNC_PROGRAM_TYPE + "<br>" +
                    QCoreApplication::translate("FormHome", "built on") + " " + __DATE__ + " " + __TIME__;

    QMessageBox msgBox(this);

    msgBox.setText(
        PROGRAM_NAME + "<br><br>" +
        QCoreApplication::translate("FormHome", "Company") + ":<br>" + QCoreApplication::translate("FormHome", "OOO NPP Meatec") + "<br><a href='https://meatec.ru/'>meatec.ru</a><br><br>" +
        QCoreApplication::translate("FormHome", "Email") + ":<br>" + "<a href='mailto:support@meatec.ru'>support@meatec.ru</a><br><br>" +
        QCoreApplication::translate("FormHome", "Author") + ":<br>" + QCoreApplication::translate("FormHome", "Mikhail Menshikov")
    );

    msgBox.exec();
}

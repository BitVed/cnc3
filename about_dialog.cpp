#include "about_dialog.h"
#include "main.h"

// #include <qwt_global.h>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QFormLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QScreen>
#include <QTabWidget>
#include <QVBoxLayout>

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("About AGELTECH CNC"));
    auto *layout = new QVBoxLayout(this);
    auto *tabs = new QTabWidget(this);
    layout->addWidget(tabs);

    auto *info = new QWidget;
    auto *infoLayout = new QVBoxLayout(info);
    auto *fields = new QFormLayout;
    infoLayout->addLayout(fields);
#ifdef STONE
    fields->addRow(tr("Application"), new QLabel(tr("AGELTECH CNC — Diamond wire saw edition")));
#else
    fields->addRow(tr("Application"), new QLabel(tr("AGELTECH CNC — Wire EDM edition")));
#endif
    fields->addRow(tr("Version"), new QLabel(QString::fromLatin1(APP_VER)));
    fields->addRow(tr("Company"), new QLabel(QStringLiteral("AGELTECH GmbH")));
    fields->addRow(tr("Location"), new QLabel(tr("Hanau, Germany")));
    auto *contact = new QLabel(QStringLiteral("<a href='mailto:info@ageltech.de'>info@ageltech.de</a>"));
    contact->setOpenExternalLinks(true);
    fields->addRow(tr("Contact"), contact);
    auto *website = new QLabel(QStringLiteral("<a href='https://ageltech.de/'>ageltech.de</a>"));
    website->setOpenExternalLinks(true);
    fields->addRow(tr("Website"), website);
    fields->addRow(tr("Software author"), new QLabel(QStringLiteral("Mikhail Menshikov")));

    // fields->addRow(tr("Qwt (build version)"), new QLabel(QString::fromLatin1(QWT_VERSION_STR)));

    // auto *credits = new QLabel(tr("This application uses Qt %1 under the GNU LGPL version 3 "
    //                               "and is based in part on the work of the Qwt project.").arg(
    //                                   QString::fromLatin1(qVersion())));
    auto *credits = new QLabel(
        tr("This application uses Qt %1 under the GNU LGPL version 3.")
            .arg(QString::fromLatin1(qVersion()))
        );
    credits->setWordWrap(true);
    infoLayout->addWidget(credits);
    infoLayout->addStretch();
    tabs->addTab(info, tr("About AGELTECH CNC"));

    auto *notices = new QWidget;
    auto *noticeLayout = new QVBoxLayout(notices);
    auto *selector = new QComboBox;
    selector->setAccessibleName(tr("License or notice"));
    selector->addItem(tr("Qt — GNU LGPL version 3"), QStringLiteral("LGPL-3"));
    selector->addItem(tr("Qt — GNU GPL version 3 (incorporated by LGPLv3)"), QStringLiteral("GPL-3"));
    selector->addItem(tr("Qt 6.12.0 — third-party notices"), QStringLiteral("Qt-attributions-6.12.0.txt"));
    // selector->addItem(tr("Qwt — Qwt License 1.0 and GNU LGPL version 2.1"), QStringLiteral("Qwt.txt"));
    selector->addItem(tr("STM32 firmware — HAL and ST device files (BSD-3-Clause)"), QStringLiteral("STM32-BSD.txt"));
    selector->addItem(tr("STM32 firmware — Arm CMSIS-Core (Apache 2.0)"), QStringLiteral("Apache-2.0"));
    selector->addItem(tr("STM32 firmware — USB and ST-generated files (SLA0044)"), QStringLiteral("STM32-SLA0044.txt"));
    noticeLayout->addWidget(selector);

    auto *text = new QPlainTextEdit;
    text->setReadOnly(true);
    noticeLayout->addWidget(text);
    auto showNotice = [selector, text] {
        QFile file(QStringLiteral(":/cnc3/licenses/") + selector->currentData().toString());
        if (file.open(QIODevice::ReadOnly)) {
            text->setPlainText(QString::fromUtf8(file.readAll()));
        } else {
            text->setPlainText(tr("The selected license text could not be opened."));
        }
    };
    connect(selector, &QComboBox::currentIndexChanged, this, showNotice);
    showNotice();
    tabs->addTab(notices, tr("Third-party notices"));

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    const QSize available = screen()->availableGeometry().size();
    resize(QSize(720, 440).boundedTo(available * 0.9));
}

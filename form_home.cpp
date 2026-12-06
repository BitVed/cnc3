#include <QTimer>
#include <QDebug>
#include <QProcess>
#include <QMessageBox>
#include <QScrollArea>

#include "form_home.h"
#include "welcome_widget.h"
#include "aux_items.h"
#include "cnc.h"
#include "debug.h"

using namespace std;

FormHome::FormHome(ProgramParam& par, QWidget *parent) : QWidget(parent), par(par) {
    this->setObjectName(tr("Home"));
    createButtons();

    QHBoxLayout *hboxApps = new QHBoxLayout;

    treeApps = new QTreeWidget;
    treeApps->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    treeApps->setHeaderHidden(true);
    treeApps->setWordWrap(true);
    treeApps->setAutoFillBackground(true);
    treeApps->setColumnCount(1);

    stackedWidget = new QStackedWidget;
    auto addPage = [this](const QString &name, QWidget *page) {
        auto *item = new QTreeWidgetItem(treeApps);
        item->setText(0, name);

        auto *scroll = new QScrollArea;
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        scroll->setWidget(page);
        stackedWidget->addWidget(scroll);
    };

    widgetWelcome = new WelcomeWidget;
    widgetSlicing = new SlicingWidget(par, this);
    widgetComb = new SlotsWidget(par, this);
    addPage(tr("Welcome"), widgetWelcome);
    addPage(tr("Slicing"), widgetSlicing);
    addPage(tr("Slots"), widgetComb);
#ifndef STONE
    widgetUVSizing = new UVSizingWidget(par, this);
    addPage(tr("Tapered Cutting"), widgetUVSizing);
    connect(widgetUVSizing, &UVSizingWidget::clicked, this, [this]() { emit editPageClicked(true); });
#endif

    hboxApps->addWidget(treeApps);
    hboxApps->addWidget(stackedWidget, 1);
    hboxApps->setStretch(0, 2);
    hboxApps->setStretch(1, 12);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->addLayout(hboxApps);
    mainLayout->addLayout(gridButtons);

    this->setLayout(mainLayout);

    connect(treeApps, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem *item) {
        if (item)
            stackedWidget->setCurrentIndex(treeApps->indexOfTopLevelItem(item));
    });
    connect(widgetSlicing, &SlicingWidget::clicked, this, [this]() { emit editPageClicked(true); });
    connect(widgetComb, &SlotsWidget::clicked, this, [this]() { emit editPageClicked(true); });
    moveToWelcomeWidget();
}

void FormHome::moveToWelcomeWidget() {
    treeApps->setCurrentItem(treeApps->topLevelItem(0));
}

FormHome::~FormHome() {}

void FormHome::createButtons() {
    btnHome = new QPushButton(tr("Home"));
    btnHome->setEnabled(false);

    btnContour = new QPushButton(tr("Contour"));
    btnContour->setStatusTip(tr("Load and edit contour"));

    btnGCode = new QPushButton(tr("G-code"));
    btnGCode->setStatusTip(tr("Open G-code editor"));

    btnRun = new QPushButton(tr("Run"));
    btnRun->setStatusTip(tr("Open Work panel"));

    btnSettings = new QPushButton(tr("Settings"));
    btnSettings->setStatusTip(tr("Change CNC settings"));

    btnPult = new QPushButton(tr("Pult"));
    btnPult->setStatusTip(tr("Manual ruling of the CNC"));

#ifndef STONE
    btnCenter = new QPushButton(tr("Center"));
#else
    btnCenter = new QPushButton;
    btnCenter->setEnabled(false);
#endif

    btnRec = new QPushButton(tr("Recovery"));
    btnRec->setStatusTip(tr("Recovery the last job"));

    btn8 = new QPushButton;
    btn8->setEnabled(false);

    btn9 = new QPushButton;
    btn9->setEnabled(false);

#if defined(TEST_PANEL)
    btnTest = new QPushButton(tr("Test"));
    btnTest->setStatusTip(tr("Diagnostic Panel"));
#else
    btnTest = new QPushButton;
    btnTest->setEnabled(false);
#endif

    btnMinimize = new QPushButton(tr("Minimize"));
    btnMinimize->setStatusTip(tr("Minimize CNC program and open Linux desktop"));

    btnShutdown = new QPushButton(tr("Shutdown"));
    btnShutdown->setStatusTip(tr("Turn off the computer"));
//    btnShutdown->setEnabled(false);

    btnHelp = new QPushButton(tr("Help"));
    btnHelp->setStatusTip(tr("Open Help") + "   F1");
    btnHelp->setShortcut(QKeySequence::HelpContents);

    buttons = {
        btnHome, btnContour, btnGCode, btnRun, btnSettings, btnPult, btnCenter, btnRec,
        btn8, btn9, btnTest, btnMinimize, btnShutdown, btnHelp
    };

    gridButtons = new QGridLayout;

    gridButtons->addWidget(btnHome, 0, 0);
    gridButtons->addWidget(btnContour, 0, 1);
    gridButtons->addWidget(btnGCode, 0, 2);
    gridButtons->addWidget(btnRun, 0, 3);
    gridButtons->addWidget(btnSettings, 0, 4);
    gridButtons->addWidget(btnPult, 0, 5);

#ifndef STONE
    gridButtons->addWidget(btnCenter, 0, 6);
    gridButtons->addWidget(btnRec, 0, 7);
#else
    gridButtons->addWidget(btnRec, 0, 6);
    gridButtons->addWidget(btnCenter, 0, 7);
#endif

    gridButtons->addWidget(btn8, 0, 8);
    gridButtons->addWidget(btn9, 0, 9);
    gridButtons->addWidget(btnTest, 0, 10);
    gridButtons->addWidget(btnMinimize, 0, 11);
    gridButtons->addWidget(btnShutdown, 0, 12);
    gridButtons->addWidget(btnHelp, 0, 13);

    connect(btnContour, &QPushButton::clicked, this, [&]() { emit contourPageClicked(); });
    connect(btnGCode, &QPushButton::clicked, this, [&]() { emit editPageClicked(); });
    connect(btnRun, &QPushButton::clicked, this, [&]() { emit runPageClicked(false); });
    connect(btnSettings, &QPushButton::clicked, this, [&]() { emit settingsPageClicked(); });
    connect(btnPult, &QPushButton::clicked, this, [&]() { emit pultPageClicked(); });
    connect(btnCenter, &QPushButton::clicked, this, [&]() { emit centerPageClicked(); });

    connect(btnRec, &QPushButton::clicked, this, [&]() {
#ifdef STONE
        if (ProgramParam::pultRecoveryBlocked()) {
            QMessageBox::information(this, tr("Recovery"), tr("Recovery is not available after manual movement."));
            return;
        }
#endif
        if (btnRec->signalsBlocked())
            return;

        btnRec->blockSignals(true);
        btnRec->setEnabled(false);

        par.loadBackup();

        if (!par.gcode.empty()) {
            // Local backup has high priority
            if (!par.cncContext.valid()) {
                cnc_context_t mcu_ctx = par.cnc.readBackup();
                toDebug(&mcu_ctx);

                if (mcu_ctx.field.backup_valid) { // todo: check parameters
                    par.cncContext.set(mcu_ctx);
                }
            } else
                toDebug(&par.cncContext.get());

            // upload backup to MCU
            emit runPageClicked(true);
        }

        btnRec->blockSignals(false);
        btnRec->setEnabled(true);
    });

    connect(btnTest, &QPushButton::clicked, this, [&]() { emit testPageClicked(); });
    connect(btnMinimize, &QPushButton::clicked, this, [&]() { emit programMinimize(); });

    connect(btnShutdown, &QPushButton::clicked, this, [=]() {
        QMessageBox msgBox(this);
//        msgBox.setIcon(QMessageBox::Question); // don't work
        msgBox.setIcon(QMessageBox::Icon::NoIcon);
        msgBox.setWindowTitle(tr("Power off dialog"));
        msgBox.setText(R"(<b>)" + tr("Are you sure you want to turn off the computer now") + "?" + R"(</b>)");
//        msgBox.setInformativeText(tr("Quit?"));
        QPushButton *btnYes = msgBox.addButton(tr("Yes"), QMessageBox::ActionRole);
        QPushButton *btnNo = msgBox.addButton(tr("No"), QMessageBox::ActionRole);
        msgBox.setDefaultButton(btnNo);
        msgBox.exec();

        if (msgBox.clickedButton() == btnYes) {
#ifdef LINUX
            QProcess::startDetached("shutdown -P +0");
            qApp->quit();
#else
//            QProcess::startDetached("shutdown -s -f -t 00");
            QProcess::startDetached("shutdown", {"-s", "-f", "-t", "00"});
#endif
        }
    });

    connect(btnHelp, &QPushButton::clicked, this, [&]() { emit helpPageClicked(help_file); });    
}

// included reconnect
void FormHome::connectCnc(bool reset) {
    static int attempt_cnt = 1;
    string mcu_ver, fpga_ver;

    if (reset)
        attempt_cnt = 1;

    if (attempt_cnt > CONNECTION_ATTEMPTS) {
        if (par.cnc.isOpen())
            widgetWelcome->setConnectionStatus(tr("Error") + ": " + tr("No connection. Check conection between computer and CNC board"));
        else
            widgetWelcome->setConnectionStatus(tr("Error") + ": " + tr("Serial port is not found"));

        return;
    }

    par.cncConnected = false;
    par.cnc.reconnect();

    widgetWelcome->setConnectionStatus(tr("Connecting") + "... " + tr("Attempt") + " " + QString::number(attempt_cnt));
    qDebug() << "Connecting... Attempt " + QString::number(attempt_cnt);

    attempt_cnt++;

    if (!par.cnc.isOpen()) {
        QTimer::singleShot(5000, this, [&](){ this->connectCnc(false); });
        return;
    }

    if (!par.cnc.reset()) {
        QTimer::singleShot(5000, this, [&](){ this->connectCnc(false); });
        return;
    }
//    par.cnc.writeInputLevel(CncParam::inputLevel); // - There is in the reset command

    mcu_ver = par.cnc.readVersion();
    if (par.cnc.com().hasError()) {
        QTimer::singleShot(5000, this, [&](){ this->connectCnc(false); });
        return;
    }

    fpga_ver = par.cnc.m_fpga.readVersion();
    if (par.cnc.com().hasError()) {
        QTimer::singleShot(5000, this, [&](){ this->connectCnc(false); });
        return;
    }

    par.cncConnected = true;
    widgetWelcome->showVersions(QString::fromStdString(mcu_ver), QString::fromStdString(fpga_ver));
}

void FormHome::setFontPointSize(int pointSize) {
    for (QPushButton* b: buttons) {
        QFont font = b->font();
        font.setPointSize(pointSize);
        b->setFont(font);
//        b->setStyleSheet("font: bold");
    }

    QFont font = treeApps->font();
    font.setPointSize(pointSize);
    treeApps->setFont(font);

    widgetWelcome->setFont(font);
    widgetSlicing->setFontPointSize(pointSize);
    widgetComb->setFontPointSize(pointSize);
#ifndef STONE
    widgetUVSizing->setFontPointSize(pointSize);
#endif
}

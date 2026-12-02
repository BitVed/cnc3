#include "form_pult.h"
#include <QDebug>
#include <QTimer>
#include <QSignalBlocker>
#include <stdexcept>

using namespace std;

FormPult::FormPult(ProgramParam& par, QWidget *parent) :
    QWidget(parent), par(par), m_cncReaderEna(false), m_adcEnable(false), cutStateAbortReq(false), wireSpeedMode(WireSpeed::Mode::MMM)
{
    this->setObjectName(tr("CNC Pult"));
    pultWidget = new PultWidget;
    createButtonLayout();

//    setFontPointSize(14);

    QLabel* labelTitle = new QLabel(R"(<h1>)" + tr("Pult") + R"(</h1>)");

    mainLayout = new QVBoxLayout;
    mainLayout->addWidget(labelTitle, 0, Qt::AlignCenter);
    mainLayout->addWidget(pultWidget);
    mainLayout->addLayout(gridButtons);

    this->setLayout(mainLayout);

    m_cncPollTimer.setSingleShot(true);
    m_adcPollTimer.setSingleShot(true);

    connect(&m_cncPollTimer, &QTimer::timeout, this, &FormPult::readCutState);
    connect(&m_adcPollTimer, &QTimer::timeout, this, &FormPult::readAdc);

    connect(pultWidget->btnStart, &QPushButton::clicked, this, [&](bool) {
        this->on_btnMove_clicked();
        m_running_reg = false;
    });

    connect(pultWidget->btnReverse, &QPushButton::clicked, this, [&](bool) {
        this->on_btnMove_clicked(true);
        m_running_reg = false;
    });

    connect(pultWidget->btnSet, &QPushButton::clicked, this, &FormPult::on_btnSet_clicked);
    connect(pultWidget->btnCancel, &QPushButton::clicked, this, &FormPult::on_btnCancel_clicked);

//    bindNumberButtons(numWidth, btnWidthInc, btnWidthDec);

//    connect(sender, &Sender::valueChanged,
//        [=]( const QString &newValue ) { receiver->updateValue( "senderValue", newValue ); }
//    );
}

FormPult::~FormPult() {
    stopCncReader();
    stopAdc();
}

void FormPult::setFontPointSize(int pointSize) {
    pultWidget->setFontPointSize(pointSize);

    for (QPushButton* b: buttons) {
        QFont font = b->font();
        font.setPointSize(pointSize);
        b->setFont(font);
    }

    for (QSpinBox* const numBox: nums) {
        QFont font = numBox->font();
        font.setPointSize(pointSize);
        numBox->setFont(font);
    }

    for (QLabel* const label: labels) {
        QFont font = label->font();
        font.setPointSize(pointSize);
        label->setFont(font);
    }
}

void FormPult::addButtons() {
    m_btnHome = new QPushButton(tr("Home"));
    m_btnHome->setStatusTip(tr("Go to the Home panel") + "   Alt+H");
    m_btnHome->setShortcut(QKeySequence("Alt+H"));

    btnHelp = new QPushButton(tr("Help"));
    btnHelp->setStatusTip(tr("Open Help") + "   F1");
    btnHelp->setShortcut(QKeySequence::HelpContents);

    m_btnWireBreak = new QPushButton(tr("WB CTRL"));
    m_btnWireBreak->setCheckable(true);
    m_btnWireBreak->setStatusTip(tr("Wire break control on/off"));

    m_btnPump = new QPushButton(tr("Pump"));
    m_btnPump->setCheckable(true);
    m_btnPump->setStatusTip(tr("Pump on/off"));

    m_btnWireDrive = new QPushButton(tr("Wire"));
    m_btnWireDrive->setCheckable(true);
    m_btnWireDrive->setStatusTip(tr("Wire drive on/off"));

    m_btnWireSpeedDec = new QPushButton(tr("DEC"));
    m_btnWireSpeedDec->setStatusTip(tr("Decrease wire speed"));

    m_btnWireSpeedInc = new QPushButton(tr("INC"));
    m_btnWireSpeedInc->setStatusTip(tr("Increase wire speed"));

    m_btnHighVolt = new QPushButton;
    m_btnHighVolt->setCheckable(true);
#ifndef STONE    
    m_btnHighVolt->setText(tr("High Voltage"));
    m_btnHighVolt->setStatusTip(tr("Enable High Voltage"));
#else
    m_btnHighVolt->setEnabled(false);
#endif

#ifndef STONE
    m_btnLowHighVolt = new QPushButton;
    m_btnLowHighVolt->setText(tr("Low High Volt."));
    m_btnLowHighVolt->setCheckable(true);
    m_btnLowHighVolt->setStatusTip(tr("Enable Low High Voltage"));
#endif

    m_btnCurrentDec = new QPushButton;
#ifndef STONE
    m_btnCurrentDec->setText(tr("DEC"));
#else
    m_btnCurrentDec->setEnabled(false);
#endif

    m_btnCurrentInc = new QPushButton;
#ifndef STONE
    m_btnCurrentInc->setText(tr("INC"));
#else
    m_btnCurrentInc->setEnabled(false);
#endif

    m_btnWidthDec = new QPushButton;
#ifndef STONE
    m_btnWidthDec->setText(tr("DEC"));
#else
    m_btnWidthDec->setEnabled(false);
#endif

    m_btnWidthInc = new QPushButton;
#ifndef STONE
    m_btnWidthInc->setText(tr("INC"));
#else
    m_btnWidthInc->setEnabled(false);
#endif

    m_btnRatioDec = new QPushButton;
#ifndef STONE
    m_btnRatioDec->setText(tr("DEC"));
#else
    m_btnRatioDec->setEnabled(false);
#endif

    m_btnRatioInc = new QPushButton;
#ifndef STONE
    m_btnRatioInc->setText(tr("INC"));
#else
    m_btnRatioInc->setEnabled(false);
#endif

    buttons = {
        m_btnHome, btnHelp, m_btnWireBreak, m_btnPump, m_btnWireDrive, m_btnWireSpeedDec, m_btnWireSpeedInc,
        m_btnHighVolt, m_btnCurrentDec, m_btnCurrentInc, m_btnWidthDec, m_btnWidthInc, m_btnRatioInc, m_btnRatioDec
#ifndef STONE
        , m_btnLowHighVolt
#endif
    };

#ifdef STONE
    gridButtons->addWidget(m_btnHome, 1, 0);
    gridButtons->addWidget(m_btnWireBreak, 1, 1);
    gridButtons->addWidget(m_btnPump, 1, 2);
    gridButtons->addWidget(m_btnWireDrive, 1, 3);
    gridButtons->addWidget(m_btnWireSpeedDec, 1, 4);
    gridButtons->addWidget(m_btnWireSpeedInc, 1, 5);
    gridButtons->addWidget(m_btnHighVolt, 1, 6);
    gridButtons->addWidget(m_btnCurrentDec, 1, 7);
    gridButtons->addWidget(m_btnCurrentInc, 1, 8);
    gridButtons->addWidget(m_btnWidthDec, 1, 9);
    gridButtons->addWidget(m_btnWidthInc, 1, 10);
    gridButtons->addWidget(m_btnRatioDec, 1, 11);
    gridButtons->addWidget(m_btnRatioInc, 1, 12);
#else
    gridButtons->addWidget(m_btnHome, 0, 0);

    gridButtons->addWidget(m_btnWireBreak, 1, 0);
    gridButtons->addWidget(m_btnPump, 1, 1);
    gridButtons->addWidget(m_btnWireDrive, 1, 2);
    gridButtons->addWidget(m_btnWireSpeedDec, 1, 3);
    gridButtons->addWidget(m_btnWireSpeedInc, 1, 4);
    gridButtons->addWidget(m_btnHighVolt, 1, 5);
    gridButtons->addWidget(m_btnCurrentDec, 1, 6);
    gridButtons->addWidget(m_btnCurrentInc, 1, 7);
    gridButtons->addWidget(m_btnWidthDec, 1, 8);
    gridButtons->addWidget(m_btnWidthInc, 1, 9);
    gridButtons->addWidget(m_btnRatioDec, 1, 10);
    gridButtons->addWidget(m_btnRatioInc, 1, 11);
    gridButtons->addWidget(m_btnLowHighVolt, 1, 12);
#endif
    gridButtons->addWidget(btnHelp, 1, 13);

    connect(m_btnHome, &QPushButton::clicked, this, &FormPult::on_btnHome_clicked);
    connect(btnHelp, &QPushButton::clicked, this, [&]() { emit helpPageClicked(help_file); });

    connect(m_btnWireDrive, &QPushButton::clicked, this, [&]() {
        try {
            par.cnc.writeRollEnable( m_btnWireDrive->isChecked() );
        } catch (...) {}
    });

    connect(m_btnPump, &QPushButton::clicked, this, [&]() {
        try {
            par.cnc.writePumpEnable( m_btnPump->isChecked() );
        } catch (...) {}
    });

    connect(m_btnWireBreak, &QPushButton::clicked, this, [&]() {
        try {
            par.cnc.writeWireEnable( m_btnWireBreak->isChecked() );
        } catch (...) {}
    });

    connect(m_btnHighVolt, &QPushButton::clicked, this, [&]() {
        try {
            par.cnc.writeEnableHighVoltage( m_btnHighVolt->isChecked() );
        } catch (...) {}
    });

    connect(pultWidget->btnHold, &QPushButton::clicked, this, [&]() {
        try {
            par.cnc.writeHoldEnable( pultWidget->btnHold->isChecked() );
        } catch (...) {}
    });

    connect(m_btnWireSpeedInc, &QPushButton::clicked, this, [&]() { numWireSpeed->stepUp(); });
    connect(m_btnWireSpeedDec, &QPushButton::clicked, this, [&]() { numWireSpeed->stepDown(); });
    connect(m_btnCurrentInc,   &QPushButton::clicked, this, [&]() { numCurrent->stepUp(); });
    connect(m_btnCurrentDec,   &QPushButton::clicked, this, [&]() { numCurrent->stepDown(); });
    connect(m_btnWidthInc,     &QPushButton::clicked, this, [&]() { numWidth->stepUp(); });
    connect(m_btnWidthDec,     &QPushButton::clicked, this, [&]() { numWidth->stepDown(); });
    connect(m_btnRatioInc,     &QPushButton::clicked, this, [&]() { numRatio->stepUp(); });
    connect(m_btnRatioDec,     &QPushButton::clicked, this, [&]() { numRatio->stepDown(); });

#ifndef STONE
    connect(m_btnLowHighVolt,  &QPushButton::clicked, this, [&]() {
        par.cnc.writeEnableLowHighVolt(m_btnLowHighVolt->isChecked());
    });
#endif
}

void FormPult::createButtonLayout() {
    numWireSpeed = new QSpinBox;
    numWireSpeed->setRange(1, 7);
    numWidth = new QSpinBox;
    numWidth->setRange(2, 99);
    numRatio = new QSpinBox;
    numRatio->setRange(2, 32);
    numCurrent = new QSpinBox;
    numCurrent->setRange(0, 11);

    nums = {numWireSpeed, numCurrent, numWidth, numRatio};

    labelRoll = new QLabel(tr("Wire Speed") + ": ");
    labelRoll->setBuddy(numWireSpeed);
    labelWidth = new QLabel(tr("Width") + ": ");
    labelWidth->setBuddy(numWidth);
    labelRatio = new QLabel(tr("Ratio") + ": ");
    labelRatio->setBuddy(numRatio);
    labelCurrent = new QLabel(tr("Current") + ": ");
    labelCurrent->setBuddy(numCurrent);

    labels = {labelRoll, labelWidth, labelRatio, labelCurrent};

    groupRoll = new QGroupBox;
    groupWidth = new QGroupBox;
    groupRatio = new QGroupBox;
    groupCurrent = new QGroupBox;

    groupRoll->setLayout(new QHBoxLayout);
    groupRoll->layout()->addWidget(labelRoll);
    groupRoll->layout()->addWidget(numWireSpeed);

    groupWidth->setLayout(new QHBoxLayout);
    groupWidth->layout()->addWidget(labelWidth);
    groupWidth->layout()->addWidget(numWidth);

    groupRatio->setLayout(new QHBoxLayout);
    groupRatio->layout()->addWidget(labelRatio);
    groupRatio->layout()->addWidget(numRatio);

    groupCurrent->setLayout(new QHBoxLayout);
    groupCurrent->layout()->addWidget(labelCurrent);
    groupCurrent->layout()->addWidget(numCurrent);

    gridButtons = new QGridLayout;

#ifdef STONE
    gridButtons->addWidget(groupRoll, 0, 4, 1, 2);
#else
    gridButtons->addWidget(groupRoll, 0, 3, 1, 2);

    gridButtons->addWidget(groupCurrent, 0, 6, 1, 2);
    gridButtons->addWidget(groupWidth, 0, 8, 1, 2);
    gridButtons->addWidget(groupRatio, 0, 10, 1, 2);
#endif

    connect(numWireSpeed, QOverload<int>::of(&QSpinBox::valueChanged), this, [=](int x) { par.cnc.writeWireSpeed(static_cast<unsigned>(x)); });
    connect(numWidth,   QOverload<int>::of(&QSpinBox::valueChanged), this, [=](int x) { par.cnc.writePulseWidth(static_cast<unsigned>(x)); });
    connect(numRatio,   QOverload<int>::of(&QSpinBox::valueChanged), this, [=](int x) { par.cnc.writePulseRatio(static_cast<unsigned>(x)); });
    connect(numCurrent, QOverload<int>::of(&QSpinBox::valueChanged), this, [=](int x) { par.cnc.writeCurrentIndex(static_cast<unsigned>(x)); });

    //
    WireSpeed speed;
    pultWidget->numSpeed->setDecimals(2);
    pultWidget->numSpeed->setSingleStep(0.01);
    pultWidget->numSpeed->setRange(speed.min(), speed.max());
    pultWidget->numSpeed->setValue(speed.get());

    // don't work, because speed was written into FPGA
//    connect(pultWidget->numSpeed, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [=](double x) {
//        WireSpeed speed(x, wireSpeedMode);
//        par.cnc.writeSpeed(speed);
//    });

#ifdef STONE
    pultWidget->numSpeed->setKeyboardTracking(false);

    connect(pultWidget->numSpeed, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double) {
            onStoneFeedRateChanged();
    });
#endif

    connect(pultWidget->speedMMM, &QRadioButton::clicked, this, [&]() {
#ifdef STONE
        const QSignalBlocker blocker(pultWidget->numSpeed);
#endif

        if (wireSpeedMode != WireSpeed::Mode::MMM) {
            WireSpeed speed(pultWidget->numSpeed->value(), wireSpeedMode);
            wireSpeedMode = WireSpeed::Mode::MMM;
            speed.changeMode(wireSpeedMode);
            pultWidget->numSpeed->setDecimals(2);
            pultWidget->numSpeed->setSingleStep(0.01);
            pultWidget->numSpeed->setRange(speed.min(), speed.max());
            pultWidget->numSpeed->setValue(speed.get());
        }
    });
    connect(pultWidget->speedUMS, &QRadioButton::clicked, this, [&]() {
#ifdef STONE
        const QSignalBlocker blocker(pultWidget->numSpeed);
#endif

        if (wireSpeedMode != WireSpeed::Mode::UMS) {
            WireSpeed speed(pultWidget->numSpeed->value(), wireSpeedMode);
            wireSpeedMode = WireSpeed::Mode::UMS;
            speed.changeMode(wireSpeedMode);
            pultWidget->numSpeed->setDecimals(1);
            pultWidget->numSpeed->setSingleStep(0.1);
            pultWidget->numSpeed->setRange(speed.min(), speed.max());
            pultWidget->numSpeed->setValue(speed.get());            
        }
    });

    addButtons();
}

void FormPult::init() {
    _init();

    if (!m_cncReaderEna)
        startCncReader();

#ifndef STONE
    startAdc();
#endif
}

void FormPult::_init() {
#ifdef STONE
    controlsEnable(false, true);
    m_btnHome->setEnabled(true);
#else
    controlsEnable(true, true);
#endif
    m_running_reg = false;
}

void FormPult::on_btnHome_clicked() {
    stopCncReader();
    stopAdc();
    emit homePageClicked();
}

#ifndef STONE
void FormPult::on_btnMove_clicked(bool dir) {
    int32_t nx = pultWidget->getMoveN(0);
    int32_t ny = pultWidget->getMoveN(1);
    int32_t nu = pultWidget->getMoveN(2);
    int32_t nv = pultWidget->getMoveN(3);
    if (dir) {
        nx = -nx;
        ny = -ny;
        nu = -nu;
        nv = -nv;
    }

    try {
        const CncContext ctx = par.cnc.readCncContext();

        if (!ctx.valid() || !ctx.isIdle())
            return;

        if (!par.cnc.writeHoldEnable(true))
            return;

        if (par.cnc.directMoveOn(   nx, pultWidget->scale(0), ny, pultWidget->scale(1),
                                    nu, pultWidget->scale(2), nv, pultWidget->scale(3), pultWidget->speed()))
        {
            if (!dir)
                pultWidget->rememberMoveTarget(ctx, nx, ny, nu, nv);
        }
    } catch (...) {}
}
#endif

void FormPult::on_btnSet_clicked() {
    int32_t nx = pultWidget->getSetN(0);
    int32_t ny = pultWidget->getSetN(1);
    int32_t nu = pultWidget->getSetN(2);
    int32_t nv = pultWidget->getSetN(3);
    int32_t enc_x = pultWidget->getSetEncN(0);
    int32_t enc_y = pultWidget->getSetEncN(1);
    m_running_reg = false;

    try {
        par.cnc.directSetPos(nx, ny, nu, nv, enc_x, enc_y);
    } catch (...) {}
}

#ifndef STONE
void FormPult::on_btnCancel_clicked() {
    m_running_reg = false;

    try {
        par.cnc.cancelReq();
    } catch (...) {}
}
#endif

void FormPult::startCncReader() {
    if (!m_cncReaderEna && par.cnc.isOpen()) {
        qDebug() << "CNC reader: Start";
        m_cncReaderEna = true;
        readCutState();
    }
}

void FormPult::stopCncReader() {
    qDebug() << "CNC reader: Stop";

    m_cncReaderEna = false;
    m_cncPollTimer.stop();
}

void FormPult::blockSignals(bool value) {
    m_btnWireDrive->blockSignals(value);
    m_btnPump->blockSignals(value);
    m_btnWireBreak->blockSignals(value);
    m_btnHighVolt->blockSignals(value);
#ifndef STONE
    m_btnLowHighVolt->blockSignals(value);
#endif

    numWireSpeed->blockSignals(value);
    numWidth->blockSignals(value);
    numRatio->blockSignals(value);
    numCurrent->blockSignals(value);

    pultWidget->btnHold->blockSignals(value);
    pultWidget->btnCancel->blockSignals(value);
}

void FormPult::readCutState() {
    if (m_cncReaderEna) {
//        qDebug()<<"CNC reader: Reading...";

        blockSignals(true);
        try {
            const CncContext ctx = par.cnc.readCncContext();

            if (!ctx.valid())
                throw std::runtime_error("Invalid CNC context");

#ifdef STONE
            if (!ctx.isInit())
                throw std::runtime_error("CNC is not initialized");
#endif

            pultWidget->setMotorView(0, ctx.x());
            pultWidget->setMotorView(1, ctx.y());
            pultWidget->setMotorView(2, ctx.u());
            pultWidget->setMotorView(3, ctx.v());
            pultWidget->setEncoderView(0, ctx.encoderX());
            pultWidget->setEncoderView(1, ctx.encoderY());

            pultWidget->setLimitSwitches(ctx.limitSwitches());

            m_btnWireDrive->setChecked(ctx.isRollEnable());
            m_btnPump->setChecked(ctx.pumpEnabled());
            m_btnWireBreak->setChecked(ctx.wireControlEnabled());
            m_btnHighVolt->setChecked(ctx.highVoltageEnabled());

            pultWidget->btnHold->setChecked(ctx.hold());

            if (ctx.rollVelocity() < numWireSpeed->minimum()) {
                numWireSpeed->setValue(numWireSpeed->minimum());
//                qDebug("Error: MIN CNC Roll Vel: %x", static_cast<unsigned>(ctx.rollVelocity()));
            }
            else if (ctx.rollVelocity() > numWireSpeed->maximum()) {
                numWireSpeed->setValue(numWireSpeed->maximum());
                qDebug("Error: MAX CNC Roll Vel: %x", static_cast<unsigned>(ctx.rollVelocity()));
            }
            else
                numWireSpeed->setValue(ctx.rollVelocity());

            if (ctx.pulseWidth() < numWidth->minimum()) {
                numWidth->setValue(numWidth->minimum());
                qDebug("Error: MIN CNC Pulse Width: %x", static_cast<unsigned>(ctx.pulseWidth()));
            }
            else if (ctx.pulseWidth() > numWidth->maximum()) {
                numWidth->setValue(numWidth->maximum());
                qDebug("Error: MAX CNC Pulse Width: %x", static_cast<unsigned>(ctx.pulseWidth()));
            }
            else
                numWidth->setValue(ctx.pulseWidth());

            if (ctx.pulseRatio() < numRatio->minimum()) {
                numRatio->setValue(numRatio->minimum());
                qDebug("Error: MIN CNC Pulse Ratio: %x", static_cast<unsigned>(ctx.pulseRatio()));
            }
            else if (ctx.pulseRatio() > numRatio->maximum()) {
                numRatio->setValue(numRatio->maximum());
                qDebug("Error: MAX CNC Pulse Ratio: %x", static_cast<unsigned>(ctx.pulseRatio()));
            }
            else
                numRatio->setValue(ctx.pulseRatio());

#ifndef STONE
            m_btnLowHighVolt->setChecked( ctx.lowHighVoltageEnabled() );
#endif

            if (ctx.currentIndex() < numCurrent->minimum()) {
                numCurrent->setValue(numCurrent->minimum());
                qDebug("Error: MIN CNC Pulse Ratio: %x", static_cast<unsigned>(ctx.currentIndex()));
            }
            else if (ctx.currentIndex() > numCurrent->maximum()) {
                numCurrent->setValue(numCurrent->maximum());
                qDebug("Error: MAX CNC Pulse Ratio: %x", static_cast<unsigned>(ctx.currentIndex()));
            }
            else
                numCurrent->setValue(ctx.currentIndex());

            WireSpeed speed( ctx.speed() );
            speed.changeMode(wireSpeedMode);

//            if (speed.get() < speed.min()) {
//                pultWidget->numSpeed->setValue(speed.min());
//                qDebug("Error: MIN CNC Speed: %f", static_cast<double>(ctx.speed()));
//            }
//            else if (speed.get() > speed.max()) {
//                pultWidget->numSpeed->setValue(speed.max());
//                qDebug("Error: MAX CNC Speed: %f", static_cast<double>(ctx.speed()));
//            }
//            else
//                pultWidget->numSpeed->setValue(speed.get());

//            if (par.appState.isWork() && cut_state.isWork()) {
//                onFrameChanged(cut_state.frame_num,
//                               fpoint_t(cut_state.pos.x / X_SCALE, cut_state.pos.y / Y_SCALE),
//                               fpoint_t(cut_state.pos.u / U_SCALE, cut_state.pos.v /  V_SCALE)
//                               );
//            }

#ifdef STONE
            updateStoneMotion(ctx);
#else
            bool m_running = ctx.isWork();

            if (m_running_reg && !m_running)
                pultWidget->btnCancel->click();

            m_running_reg = m_running;

            if (ctx.isWork()) {
                controlsEnable(false);
            } else if (ctx.isError()) {
                par.cnc.cancelReq();
                controlsEnable(true);
                m_running_reg = false;
            } else {
                controlsEnable(true);
                m_running_reg = false;
            }
#endif
        } catch (...) {
            qWarning() << "Pult: CNC context read failed";

#ifdef STONE
            m_stoneMoving = false;
            controlsEnable(false, true);

            if (!m_stoneActive)
                m_btnHome->setEnabled(true);
#else
            controlsEnable(false, true);
            //m_running_reg = false;
#endif
        }

        blockSignals(false);

        if (m_cncReaderEna)
            m_cncPollTimer.start(POLLING_TIME);
    }
}

void FormPult::controlsEnable(bool ena, bool force) {
    if (force || m_btnHome->isEnabled() != ena) {
        pultWidget->controlsEnable(ena);
        m_btnHome->setEnabled(ena);
    }
}

void FormPult::startAdc() { // on init
    if (!par.cnc.isOpen()) {
        stopAdc();
        return;
    }

    if (!m_adcEnable) {
        qDebug() << "ADC: Start";
        m_adcEnable = true;
        readAdc();
    }
}

void FormPult::stopAdc() { // at to home
    qDebug() << "ADC: Stop";

    m_adcEnable = false;
    m_adcPollTimer.stop();
}

void FormPult::readAdc() {
    if (m_adcEnable) {
        cnc_adc_volt_t adc = par.cnc.readADCVolt();
        pultWidget->setAdc(adc);

        if (m_adcEnable)
            m_adcPollTimer.start(ADC_POLLING_TIME);
    }
}

#include "pult_widget.h"

#include <cmath>

#include <QDebug>
#include <QList>
#include <QScrollArea>
#include <QStringList>

//#include "program_param.h"

using namespace std;

PultWidget::PultWidget(QWidget *parent) :
    QWidget(parent)
{
    createView();
    createControl();    

    buttons = {btnStart, btnReverse, btnCopy, btnRemain, btnSet, btnClear, btnScaleReset, btnCancel, btnHold};
//    setFontPointSize(14);

    gridMain = new QGridLayout;

    auto *title = new QLabel("<h1>" + tr("Manual control") + "</h1>");
    gridMain->addWidget(title, 0, 0, Qt::AlignHCenter | Qt::AlignTop);
    auto *panel = new QWidget;
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    auto *fields = new QWidget;
    fields->setLayout(gridControl);
    panelLayout->addWidget(fields, 0, Qt::AlignHCenter | Qt::AlignTop);
    panelLayout->addStretch();
    gridControl->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(panel);
    panel->setAutoFillBackground(false);
    scroll->viewport()->setAutoFillBackground(false);
    gridMain->addWidget(scroll, 1, 0);
    gridMain->setColumnStretch(0, 1);
    gridMain->addLayout(gridView, 0, 1, 2, 1, Qt::AlignTop | Qt::AlignRight);
    gridMain->setRowStretch(1, 1);

    this->setLayout(gridMain);

    for (size_t i = 0; i < CncParam::AXES_NUM; i++)
        setMotorView(i, 0);

    for (size_t i = 0; i < CncParam::ENC_NUM; i++)
        setEncoderView(i, 0);
}

PultWidget::~PultWidget() {}

void PultWidget::init() {
    btnClear->click();
    FeedRate speed;
    numFeedRate->setValue(speed.get());
    feedRateMMM->click();
    moveMM->click();

    for (size_t i = 0; i < scaleNums.size(); i++)
        scaleNums[i]->setValue(CncParam::scale(i));

    for (size_t i = 0; i < encoderScaleNums.size(); i++)
        encoderScaleNums[i]->setValue(CncParam::scaleEncoder(i));
}

void PultWidget::createControl() {
    btnCopy = new QPushButton(tr("Copy"));
    btnCopy->setStatusTip(tr("Copy the current CNC position into the according task fields"));

    btnRemain = new QPushButton(tr("Remaining"));
    btnRemain->setStatusTip(tr("Calculate the remain to continue moving from the current position"));
    btnRemain->setEnabled(false);

    btnSet = new QPushButton(tr("Set"));
    btnSet->setStatusTip(tr("Set position X, Y"));

    createMmSteps();

    btnClear = new QPushButton(tr("Clear"));
    btnClear->setStatusTip(tr("Clear dX, dY, X, Y fields"));

    btnScaleReset = new QPushButton(tr("Reset"));
    btnScaleReset->setStatusTip(tr("Reset scales"));

    numMoveX = new QDoubleSpinBox;
    numMoveY = new QDoubleSpinBox;
    numMoveU = new QDoubleSpinBox;
    numMoveV = new QDoubleSpinBox;

    numSetX = new QDoubleSpinBox;
    numSetY = new QDoubleSpinBox;
    numSetU = new QDoubleSpinBox;
    numSetV = new QDoubleSpinBox;

    moveNum = {numMoveX, numMoveY, numMoveU, numMoveV};
    setNum = {numSetX, numSetY, numSetU, numSetV};
    controlNums = {
        numMoveX, numMoveY, numMoveU, numMoveV,
        numSetX, numSetY, numSetU, numSetV
    };

    numMoveX->setRange(-1000, 1000);
    numMoveX->setSingleStep(0.001);

    //
    numScaleX = new QDoubleSpinBox;
    numScaleY = new QDoubleSpinBox;
    numScaleU = new QDoubleSpinBox;
    numScaleV = new QDoubleSpinBox;
    numScaleEncX = new QDoubleSpinBox;
    numScaleEncY = new QDoubleSpinBox;

    scaleNums = {numScaleX, numScaleY, numScaleU, numScaleV};
    encoderScaleNums = {numScaleEncX, numScaleEncY};

    numAll = {numMoveX, numMoveY, numMoveU, numMoveV, numSetX, numSetY, numSetU, numSetV, numScaleX, numScaleY, numScaleU, numScaleV, numScaleEncX, numScaleEncY, numFeedRate};
    radioAll = {moveMM, moveSteps, feedRateMMM, feedRateUMS};

    for (QDoubleSpinBox* num: numAll) {
        num->setAccelerated(true);
        num->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);
    }

    createAxisLayout();

    // Move set
    moveMode = MoveMode::MM;

    for (size_t i = 0; i < controlNums.size(); i++) {
        controlNums[i]->setRange(-999.999, 999.999);
        controlNums[i]->setSingleStep(0.001);
        controlNums[i]->setDecimals(3);
        controlNums[i]->setValue(0);
    }

    connect(moveMM, &QRadioButton::clicked, this, [&]() {
        if (moveMode != MoveMode::MM) {
            moveMode = MoveMode::MM;

            for (size_t i = 0; i < controlNums.size(); i++) {
                controlNums[i]->blockSignals(true);

                double value = controlNums[i]->value();
                controlNums[i]->setValue(0);
                controlNums[i]->setRange(-999.999, 999.999);
                controlNums[i]->setSingleStep(0.001);
                controlNums[i]->setDecimals(3);
                controlNums[i]->setValue(value / scale(i));

                controlNums[i]->blockSignals(false);
            }
        }
    });
    connect(moveSteps, &QRadioButton::clicked, this, [&]() {
        if (moveMode != MoveMode::STEPS) {
            moveMode = MoveMode::STEPS;

            for (size_t i = 0; i < controlNums.size(); i++) {
                controlNums[i]->blockSignals(true);

                double value = controlNums[i]->value();
                controlNums[i]->setValue(0);

                const double maxSteps = std::round(999.999 * scale(i));
                controlNums[i]->setRange(-maxSteps, maxSteps);

                controlNums[i]->setSingleStep(1);
                controlNums[i]->setDecimals(0);
                controlNums[i]->setValue(value * scale(i));

                controlNums[i]->blockSignals(false);
            }
        }
    });

    connect(btnSet, &QPushButton::clicked, this, [&](bool) {
        pos_reg_valid = false;
        btnRemain->setEnabled(false);
    });

    connect(btnCopy, &QPushButton::clicked, this, [&]() {
        pos_reg_valid = false;
        btnRemain->setEnabled(false);
        copyMove();        
    });

    connect(btnRemain, &QPushButton::clicked, this, [&]() {
        if (!pos_reg_valid)
            return;

        pos_reg_valid = false;
        m_remainRequested = false;
        btnRemain->setEnabled(false);

        for (size_t i = 0; i < CncParam::AXES_NUM; i++) {
            const double remain = double(m_moveTarget[i]) - pos[i];

            switch (moveMode) {
            case MoveMode::MM:
                moveNum[i]->setValue(remain / scale(i));
                break;

            case MoveMode::STEPS:
                moveNum[i]->setValue(remain);
                break;
            }
        }
    });

    connect(btnScaleReset, &QPushButton::clicked, this, [&]() {
        for (size_t i = 0; i < scaleNums.size(); i++)
            scaleNums[i]->setValue(CncParam::scale(i));

        for (size_t i = 0; i < encoderScaleNums.size(); i++)
            encoderScaleNums[i]->setValue(CncParam::scaleEncoder(i));
    });

    connect(btnClear, &QPushButton::clicked, this, [&]() {
        pos_reg_valid = false;
        btnRemain->setEnabled(false);

        for (auto c : controlNums)
            c->setValue(0);
    });

    // Scale
    for (size_t i = 0; i < scaleNums.size(); i++) {
        scaleNums[i]->setRange(CncParam::SCALE_MIN, CncParam::SCALE_MAX);
        scaleNums[i]->setSingleStep(1);
        scaleNums[i]->setDecimals(0);
        scaleNums[i]->setValue(CncParam::scale(i));

        connect(scaleNums[i], QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this, i](double value) {
                    if (moveMode == MoveMode::STEPS) {
                        const double maxSteps = std::round(999.999 * value);

                        moveNum[i]->setRange(-maxSteps, maxSteps);
                        setNum[i]->setRange(-maxSteps, maxSteps);
                    }
                });
    }

    for (size_t i = 0; i < encoderScaleNums.size(); i++) {
        encoderScaleNums[i]->setRange(CncParam::SCALE_ENC_MIN, CncParam::SCALE_ENC_MAX);
        encoderScaleNums[i]->setSingleStep(1);
        encoderScaleNums[i]->setDecimals(0);
        encoderScaleNums[i]->setValue(CncParam::scaleEncoder(i));
    }
}

void PultWidget::createView() {
    QLabel* labelX = new QLabel(R"(<font color=blue>X</font>)");
    QLabel* labelY = new QLabel(R"(<font color=blue>Y</font>)");
    QLabel* labelU = new QLabel(R"(<font color=blue>U</font>)");
    QLabel* labelV = new QLabel(R"(<font color=blue>V</font>)");
    QLabel* labelX2 = new QLabel(labelX->text());
    QLabel* labelY2 = new QLabel(labelY->text());
    QLabel* labelU2 = new QLabel(labelU->text());
    QLabel* labelV2 = new QLabel(labelV->text());
    QLabel* labelX3 = new QLabel(labelX->text());
    QLabel* labelY3 = new QLabel(labelY->text());
    QLabel* labelX4 = new QLabel(labelX->text());
    QLabel* labelY4 = new QLabel(labelY->text());

    QLabel* labelSpace = new QLabel("  ");

    QLabel* labelMotor = new QLabel(tr("Motor"));
    QLabel* labelEncoder = new QLabel(tr("Encoder"));
    QLabel* labelMM = new QLabel(tr("mm"));
    QLabel* labelSteps = new QLabel(tr("steps"));
    QLabel* labelMM2 = new QLabel(labelMM->text());
    QLabel* labelSteps2 = new QLabel(labelSteps->text());

    posLabels = {
        new QLabel, new QLabel, new QLabel, new QLabel,
        new QLabel, new QLabel, new QLabel, new QLabel,
        new QLabel, new QLabel,
        new QLabel, new QLabel,
        labelX, labelY, labelU, labelV,
        labelX2, labelY2, labelU2, labelV2,
        labelX3, labelY3, labelX4, labelY4,
        labelSpace,
        labelMotor, labelEncoder
    };

    posLabelsSmall = {
        labelMM, labelSteps, labelMM2, labelSteps2
    };

    for (size_t i = 0; i < 12 && i < posLabels.size(); i++)
        setMotorView(i, 0);

    // Limit Switches
#ifdef STONE
    labelPWR = new QLabel(tr("Power loss"), this);
    labelWB  = new QLabel(tr("Wire break"), this);
    labelFB  = new QLabel(tr("Feed blocked"), this); // External stop signal for STONE version
    labelALM = new QLabel(tr("Alarm"), this);
    labelREV = new QLabel(tr("Reverse limit"), this);
    labelFWD = new QLabel(tr("Forward limit"), this);
    labelTO  = new QLabel(tr("Short circuit timeout"), this);
#else
    labelPWR = new QLabel("PWR", this);
    labelWB  = new QLabel("WB", this);
    labelFB  = new QLabel("FB", this);
    labelALM = new QLabel("ALM", this);
    labelREV = new QLabel("REV", this);
    labelFWD = new QLabel("FWD", this);
    labelTO  = new QLabel("TO", this);

    labelPWR->setToolTip(tr("Power loss"));
    labelWB->setToolTip(tr("Wire break"));
    labelFB->setToolTip(tr("Feed blocked"));
    labelALM->setToolTip(tr("Alarm"));
    labelREV->setToolTip(tr("Reverse limit"));
    labelFWD->setToolTip(tr("Forward limit"));
    labelTO->setToolTip(tr("Short circuit timeout"));
#endif

    ledLabels = {
        labelTO, labelFB, labelPWR, labelALM,
        labelWB, labelREV, labelFWD
    };

    const QColor red(0xEF, 0x30, 0x30);
    const QColor amber(0xFF, 0xBF, 0x00);

    ledPWR = new LedIndicator(red, this);
    ledWB  = new LedIndicator(red, this);
    ledFB  = new LedIndicator(amber, this);
    ledALM = new LedIndicator(red, this);
    ledREV = new LedIndicator(amber, this);
    ledFWD = new LedIndicator(amber, this);
    ledTO  = new LedIndicator(red, this);

    QGridLayout* gridLS = new QGridLayout;
    // gridLS->setHorizontalSpacing(10);
    // gridLS->setVerticalSpacing(8);

    int index = 0;
    auto addStatus = [&](LedIndicator* led, QLabel* label) {
#ifdef STONE
        gridLS->addWidget(led, index, 0, Qt::AlignCenter);
        gridLS->addWidget(label, index, 1, Qt::AlignLeft);
#else
        gridLS->addWidget(label, 0, index, Qt::AlignCenter);
        gridLS->addWidget(led,   1, index, Qt::AlignCenter);
#endif
        ++index;
    };

    addStatus(ledPWR, labelPWR);
    addStatus(ledWB, labelWB);

#ifndef STONE
    addStatus(ledTO, labelTO);
#else
    ledTO->hide();
    labelTO->hide();
#endif

    addStatus(ledFB, labelFB);
    addStatus(ledALM, labelALM);
    addStatus(ledREV, labelREV);
    addStatus(ledFWD, labelFWD);

    // ADC
    labelGap = new QLabel(tr("Gap voltage") + ": ");
    labelRev = new QLabel(tr("Reverse voltage") + ": ");
    labelWorkpiece = new QLabel(tr("Workpiece") + ": ");
    labelWire = new QLabel(tr("Wire") + ": ");
    labelHV = new QLabel(tr("High voltage") + ": ");
    labelShunt = new QLabel(tr("Shunt") + ": ");
    adcLabels = {labelGap, labelRev, labelWorkpiece, labelWire, labelHV, labelShunt};
    adcValueLabels = {new QLabel, new QLabel, new QLabel, new QLabel, new QLabel, new QLabel};

    QGridLayout* gridAdc = new QGridLayout;

    gridAdc->addWidget(labelGap, 0, 0, Qt::AlignLeft);
    gridAdc->addWidget(adcValueLabels[0], 0, 1, Qt::AlignLeft);

    gridAdc->addWidget(labelRev, 1, 0, Qt::AlignLeft);
    gridAdc->addWidget(adcValueLabels[1], 1, 1, Qt::AlignLeft);

    gridAdc->addWidget(labelWorkpiece, 2, 0, Qt::AlignLeft);
    gridAdc->addWidget(adcValueLabels[2], 2, 1, Qt::AlignLeft);

    gridAdc->addWidget(labelWire, 3, 0, Qt::AlignLeft);
    gridAdc->addWidget(adcValueLabels[3], 3, 1, Qt::AlignLeft);

    gridAdc->addWidget(labelHV, 4, 0, Qt::AlignLeft);
    gridAdc->addWidget(adcValueLabels[4], 4, 1, Qt::AlignLeft);

    gridAdc->addWidget(labelShunt, 5, 0, Qt::AlignLeft);
    gridAdc->addWidget(adcValueLabels[5], 5, 1, Qt::AlignLeft);

    for (size_t i = 0; i < adcValueLabels.size(); i++)
        setAdc(i, 0);

    // Buttons
    btnStart = new QPushButton(tr("Start"));
#ifdef STONE
    btnStart->setStatusTip(tr("Move forward a distance dX, dY"));
#else
    btnStart->setStatusTip(tr("Move forward a distance dX, dY, dU, dV"));
#endif

    btnReverse = new QPushButton(tr("Reverse"));
#ifdef STONE
    btnReverse->setStatusTip(tr("Move backward a distance -dX, -dY"));
#else
    btnReverse->setStatusTip(tr("Move backward a distance -dX, -dY, -dU, -dV"));
#endif

    btnCancel = new QPushButton(tr("Cancel"));
    btnCancel->setStatusTip(tr("Cancel current process"));
//    btnCancel->setShortcut(QKeySequence("Space"));

    btnHold = new QPushButton(tr("Hold"));
    btnHold->setCheckable(true);
    btnHold->setStatusTip(tr("Holding of stepper motors on/off"));

    labelFeedRate = new QLabel(tr("Feed rate") + ": ");

    numFeedRate = new QDoubleSpinBox;
    numFeedRate->setRange(0, 100);
    numFeedRate->setAccelerated(true);
    numFeedRate->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);

    QHBoxLayout* hSpeed = new QHBoxLayout();
    hSpeed->addWidget(labelFeedRate);
    hSpeed->addWidget(numFeedRate);
    hSpeed->addWidget(new QFrame);
    // hSpeed->addStretch();

    feedRateMMM = new QRadioButton(tr("mm/min"));
    feedRateUMS = new QRadioButton(tr("µm/s"));

    groupFeedRate = new QGroupBox;
    groupFeedRate->setLayout(new QHBoxLayout);
    groupFeedRate->layout()->addWidget(feedRateMMM);
    groupFeedRate->layout()->addWidget(feedRateUMS);

    groupFeedRate->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    feedRateMMM->click();

    // Layout
    gridView = new QGridLayout;

    // gridView->addWidget(labelMotor, 0, 0, 1, 5, Qt::AlignHCenter);
    gridView->addWidget(labelMM, 1, 1, Qt::AlignHCenter);
    gridView->addWidget(labelSteps, 1, 4, Qt::AlignHCenter);

    gridView->addWidget(labelX, 2, 0);
    gridView->addWidget(posLabels[0], 2, 1, Qt::AlignRight);
    gridView->addWidget(labelSpace, 2, 2);

    gridView->addWidget(labelY, 3, 0);
    gridView->addWidget(posLabels[1], 3, 1, Qt::AlignRight);

    gridView->addWidget(labelX2, 2, 3);
    gridView->addWidget(posLabels[4], 2, 4, Qt::AlignRight);

    gridView->addWidget(labelY2, 3, 3);
    gridView->addWidget(posLabels[5], 3, 4, Qt::AlignRight);

#ifndef STONE
    gridView->addWidget(labelU, 4, 0);
    gridView->addWidget(posLabels[2], 4, 1, Qt::AlignRight);

    gridView->addWidget(labelV, 5, 0);
    gridView->addWidget(posLabels[3], 5, 1, Qt::AlignRight);

    gridView->addWidget(labelU2, 4, 3);
    gridView->addWidget(posLabels[6], 4, 4, Qt::AlignRight);

    gridView->addWidget(labelV2, 5, 3);
    gridView->addWidget(posLabels[7], 5, 4, Qt::AlignRight);

    gridView->addWidget(labelEncoder, 6, 0, 1, 5, Qt::AlignHCenter);
    gridView->addWidget(labelMM2, 7, 1, Qt::AlignHCenter);
    gridView->addWidget(labelSteps2, 7, 4, Qt::AlignHCenter);

    gridView->addWidget(labelX3, 8, 0);
    gridView->addWidget(posLabels[8], 8, 1, Qt::AlignRight);

    gridView->addWidget(labelY3, 9, 0);
    gridView->addWidget(posLabels[9], 9, 1, Qt::AlignRight);

    gridView->addWidget(labelX4, 8, 3);
    gridView->addWidget(posLabels[10], 8, 4, Qt::AlignRight);

    gridView->addWidget(labelY4, 9, 3);
    gridView->addWidget(posLabels[11], 9, 4, Qt::AlignRight);
#endif

    // gridView->addLayout(gridLS, 10, 0, 1, 5, Qt::AlignRight);

    QWidget* statusPanel = new QWidget(this);
    gridLS->setContentsMargins(0, 0, 0, 0);
    statusPanel->setLayout(gridLS);
    statusPanel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    gridView->addWidget(statusPanel, 10, 0, 1, 5, Qt::AlignRight);

#ifndef STONE
    gridView->addLayout(gridAdc, 11, 0, 1, 5, Qt::AlignRight);
#endif

    gridView->addItem(new QSpacerItem(32, 32, QSizePolicy::Preferred, QSizePolicy::Expanding), 12, 0, 1, 5);

    gridButton = new QGridLayout;
    gridButton->addWidget(btnStart, 0, 0, 1, 2);
    gridButton->addWidget(btnReverse, 1, 0);
    gridButton->addWidget(btnCancel, 1, 1);
    gridButton->addWidget(btnHold, 2, 0, 1, 2);
    gridButton->addLayout(hSpeed, 3, 0, 1, 2);
    gridButton->addWidget(groupFeedRate, 4, 0, 1, 2);

    gridView->addLayout(gridButton, 13, 0, 1, 5, Qt::AlignRight | Qt::AlignBottom);

    gridView->setSizeConstraint(QLayout::SetFixedSize);

    connect(btnCancel, &QPushButton::clicked, this, [&]() {
        m_remainRequested = pos_reg_valid;
        btnRemain->setEnabled(false);
    });

    connect(btnStart, &QPushButton::clicked, this, [&](bool) {
        pos_reg_valid = false;
        m_remainRequested = false;
        btnRemain->setEnabled(false);
    });

    connect(btnReverse, &QPushButton::clicked, this, [&](bool) {
        pos_reg_valid = false;
        m_remainRequested = false;
        btnRemain->setEnabled(false);
    });
}

void PultWidget::createMmSteps() {
    moveMM = new QRadioButton(tr("mm"));
    moveSteps = new QRadioButton(tr("steps"));

    groupMmSteps = new QGroupBox;
    groupMmSteps->setLayout(new QHBoxLayout);
    groupMmSteps->layout()->addWidget(moveMM);
    groupMmSteps->layout()->addWidget(moveSteps);

    groupMmSteps->setFlat(true);
    groupMmSteps->layout()->setContentsMargins(0, 0, 0, 0);
    groupMmSteps->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    moveMM->click();
}

// mm/min
double PultWidget::speed() const {
    double value = numFeedRate->value();

    if (feedRateUMS->isChecked())
        value *= 60.0 / 1000.0;

    return value;
}

int32_t PultWidget::getMoveN(size_t i) const {
    if (i < CncParam::AXES_NUM) {
        double res = 0;

        switch (moveMode) {
        case MoveMode::MM:
            res = moveNum[i]->value() * scale(i);
            break;
        case MoveMode::STEPS:
            res = moveNum[i]->value();
            break;
        }

        if (res > INT32_MAX)
            res = INT32_MAX;
        else if (res < INT32_MIN)
            res = INT32_MIN;

        return static_cast<int32_t>(round(res));
    }

    return 0;
}

void PultWidget::copyMove() {
    for (size_t i = 0; i < CncParam::AXES_NUM; i++) {
        switch (moveMode) {
        case MoveMode::MM:
            moveNum[i]->setValue(pos[i] / scale(i));
            break;
        case MoveMode::STEPS:
            moveNum[i]->setValue(pos[i]);
            break;
        }
    }
}

// return number of steps
int32_t PultWidget::getSetN(size_t i) const {
    if (i < CncParam::AXES_NUM) {
        double res = 0;

        switch (moveMode) {
        case MoveMode::MM:
            res = setNum[i]->value() * scale(i);
            break;
        case MoveMode::STEPS:
            res = setNum[i]->value();
            break;
        }

        if (res > INT32_MAX)
            res = INT32_MAX;
        else if (res < INT32_MIN)
            res = INT32_MIN;

        return static_cast<int32_t>(round(res));
    }

    return 0;
}

int32_t PultWidget::getSetEncN(size_t i) const {
    if (i < CncParam::ENC_NUM) {
        double res = 0;

        switch (moveMode) {
        case MoveMode::MM:
            if (scaleEncoder(i) > 1)
                res = setNum[i]->value() * scaleEncoder(i);
            break;
        case MoveMode::STEPS:
            if (scale(i) > 1)
                res = setNum[i]->value() * scaleEncoder(i) / scale(i);
            break;
        }

        if (res > INT32_MAX)
            res = INT32_MAX;
        else if (res < INT32_MIN)
            res = INT32_MIN;

        return static_cast<int32_t>(round(res));
    }

    return 0;
}

void PultWidget::createAxisLayout() {
#ifdef STONE
    constexpr int axisCount = 2;
#else
    constexpr int axisCount = CncParam::AXES_NUM;
#endif
    const QStringList axes = {"X", "Y", "U", "V"};
    auto *commands = new QGroupBox(tr("Axis commands"));
    auto *motion = new QGridLayout(commands);
    auto *scales = new QGroupBox(tr("Scale (steps/mm)"));
    auto *calibration = new QGridLayout(scales);

    auto addLabel = [this](QGridLayout *grid, int row, int col,
                           const QString &text, Qt::Alignment align) {
        auto *label = new QLabel(text);
        grid->addWidget(label, row, col, align);
        ctrlLabels.push_back(label);
    };

    auto *tools = new QHBoxLayout;
    auto *units = new QLabel(tr("Input units"));
    ctrlLabels.push_back(units);
    tools->addWidget(units);
    tools->addWidget(groupMmSteps);
    tools->addStretch();
    tools->addWidget(btnClear);
    motion->addLayout(tools, 0, 0, 1, axisCount + 2);

    const QString move = tr("Move by (Δ)");
    const QString position = tr("Set position");
    const QString motor = tr("Motor");
    addLabel(motion, 2, 0, move, Qt::AlignLeft);
    addLabel(motion, 3, 0, position, Qt::AlignLeft);
    addLabel(calibration, 1, 0, motor, Qt::AlignLeft);

    for (int i = 0; i < axisCount; ++i) {
        const int col = i + 1;
        addLabel(motion, 1, col, axes[i], Qt::AlignCenter);
        addLabel(calibration, 0, col, axes[i], Qt::AlignCenter);
        motion->addWidget(moveNum[i], 2, col);
        motion->addWidget(setNum[i], 3, col);
        calibration->addWidget(scaleNums[i], 1, col);
        moveNum[i]->setAccessibleName(move + " " + axes[i]);
        setNum[i]->setAccessibleName(position + " " + axes[i]);
        scaleNums[i]->setAccessibleName(scales->title() + " " + motor + " " + axes[i]);
        motion->setColumnStretch(col, 1);
        calibration->setColumnStretch(col, 1);
    }

    auto *moveActions = new QHBoxLayout;
    moveActions->addWidget(btnCopy);
    moveActions->addWidget(btnRemain);
    motion->addLayout(moveActions, 2, axisCount + 1);
    motion->addWidget(btnSet, 3, axisCount + 1, Qt::AlignLeft);

#ifndef STONE
    const QString encoder = tr("Encoder");
    addLabel(calibration, 2, 0, encoder, Qt::AlignLeft);
    for (size_t i = 0; i < encoderScaleNums.size(); ++i) {
        calibration->addWidget(encoderScaleNums[i], 2, int(i) + 1);
        encoderScaleNums[i]->setAccessibleName(scales->title() + " " + encoder + " " + axes[i]);
    }
#endif
    calibration->addWidget(btnScaleReset, 1, axisCount + 1, Qt::AlignLeft);
    gridControl = new QGridLayout;
    gridControl->addWidget(commands, 0, 0);
    gridControl->addWidget(scales, 1, 0);
}

// Limit switches
void PultWidget::setLimitSwitches(CncLimitSwitches ls) {
    ledFWD->setChecked(ls.limsw_fwd);
    ledREV->setChecked(ls.limsw_rev);
    ledALM->setChecked(ls.limsw_alm);
    ledWB->setChecked(ls.wire_break);
    ledPWR->setChecked(ls.pwr);
    ledFB->setChecked(ls.fb);
    ledTO->setChecked(ls.fb_to);
}

void PultWidget::setLimitSwitches(bool fwd, bool rev, bool alarm, bool wire_break, bool pwr, bool feedback, bool fb_timeout) {
    CncLimitSwitches ls;

    ls.limsw_fwd = fwd;
    ls.limsw_rev = rev;
    ls.limsw_alm = alarm;
    ls.wire_break = wire_break;
    ls.pwr = pwr;
    ls.fb = feedback;
    ls.fb_to = fb_timeout;

    setLimitSwitches(ls);
}

// ADC
void PultWidget::setAdc(size_t adc_num, double value, bool mV_ena) {
    if (adc_num < adcValueLabels.size()) {
        if (value < 0)
            value = 0;

        if (mV_ena)
            value *= 1e3;

        int data = round(value);

        QString s;

        if (mV_ena)
            s = QString::asprintf("%d mV", data);
        else
            s = QString::asprintf("%d V", data);

        adcValueLabels[adc_num]->setText(s);
    }
}

void PultWidget::setAdc(size_t adc_num, double_valid_t value, bool mV_ena) {
//    if (!value.valid)
//        value.value = 0;

    setAdc(adc_num, value.value, mV_ena);
}

void PultWidget::setAdc(const cnc_adc_volt_t &adc) {
    setAdc(0, adc.gap);
    setAdc(1, adc.rev_gap);
    setAdc(2, adc.workpiece);
    setAdc(3, adc.wire);
    setAdc(4, adc.hv);
    setAdc(5, adc.shunt, true);
}

void PultWidget::setMotorView(size_t axis_num, int value) {
    if (axis_num < CncParam::AXES_NUM) {
        pos[axis_num] = value; // for Copy button

        bool sign = value < 0;
        unsigned abs_value = std::abs(value);

        double k = scale(axis_num);

        uint32_t value_um = static_cast<uint32_t>( std::round(double(abs_value) / k * 1e3) );

        QString s = QString::asprintf("%c%04d.%03d", sign ? '-' : ' ', value_um / 1000, value_um % 1000);
        QString s2 = QString::asprintf("%c%07d", sign ? '-' : ' ', abs_value);

        posLabels[axis_num]->setText(R"(<font color=red>)" + s + R"(</font>)");
        posLabels[axis_num + CncParam::AXES_NUM]->setText(R"(<font color=red>)" + s2 + R"(</font>)");
    }
}

void PultWidget::setEncoderView(size_t axis_num, int value) {
    if (axis_num < CncParam::ENCODERS_NUM) {
        bool sign = value < 0;
        unsigned abs_value = std::abs(value);

        double k = scaleEncoder(axis_num);

        uint32_t value_um = static_cast<uint32_t>( std::round(double(abs_value) / k * 1e3) );

        QString s = QString::asprintf("%c%04d.%03d", sign ? '-' : ' ', value_um / 1000, value_um % 1000);
        QString s2 = QString::asprintf("%c%07d", sign ? '-' : ' ', abs_value);

        posLabels[axis_num + 8]->setText(R"(<font color=red>)" + s + R"(</font>)");
        posLabels[axis_num + 8 + 2]->setText(R"(<font color=red>)" + s2 + R"(</font>)");
    }
}
//
double PultWidget::scale(size_t i) const {
    switch (i & 3) {
    case 0: return numScaleX ? numScaleX->value() : 1.0;
    case 1: return numScaleY ? numScaleY->value() : 1.0;
    case 2: return numScaleU ? numScaleU->value() : 1.0;
    case 3: return numScaleV ? numScaleV->value() : 1.0;
    default: return 1.0;
    }
}

double PultWidget::scaleEncoder(size_t i) const {
    switch (i) {
    case 0: return numScaleEncX ? numScaleEncX->value() : 1.0;
    case 1: return numScaleEncY ? numScaleEncY->value() : 1.0;
    default: return 1.0;
    }
}
//
void PultWidget::setFontPointSize(QWidget* w, int pointSize) {
    QFont font = w->font();
    font.setPointSize(pointSize);
    w->setFont(font);
}

void PultWidget::setFontPointSize(QWidget *w, double pointSize) {
    setFontPointSize(w, static_cast<int>(round(pointSize)));
}

void PultWidget::setFontPointSize(int pointSize) {
    for (QPushButton* b: buttons)
        setFontPointSize(b, pointSize);

    for (QLabel* label: posLabels) {
        label->setSizePolicy( QSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum) );
        QFont font = label->font();
        font.setPointSize(pointSize * 2);
        font.setBold(true);
        label->setFont(font);
    }

    for (QLabel* lbl: posLabelsSmall)
        setFontPointSize(lbl, pointSize * 0.8);

    for (QLabel* o: ledLabels) {
#ifdef STONE
        setFontPointSize(o, pointSize * 1.3);
#else
        setFontPointSize(o, pointSize);
#endif
    }

    for (LedIndicator* led : {
             ledPWR, ledWB, ledFB, ledALM,
             ledREV, ledFWD, ledTO
         }) {
#ifdef STONE
        setFontPointSize(led, pointSize * 1.3);
#else
        setFontPointSize(led, pointSize);
#endif
    }

    for (QLabel* o: adcLabels)
        setFontPointSize(o, pointSize);

    for (QLabel* o: adcValueLabels)
        setFontPointSize(o, pointSize);

    setFontPointSize(btnCancel, pointSize);
    setFontPointSize(btnHold, pointSize);

    for (QLabel* label: ctrlLabels)
        setFontPointSize(label, pointSize * 1.2);

    setFontPointSize(btnStart, pointSize);
    setFontPointSize(btnReverse, pointSize);
    setFontPointSize(btnCopy, pointSize);
    setFontPointSize(btnRemain, pointSize);
    setFontPointSize(btnSet, pointSize);
    setFontPointSize(btnClear, pointSize);
    setFontPointSize(btnScaleReset, pointSize);
    setFontPointSize(btnStart, pointSize);
    setFontPointSize(btnStart, pointSize);

    for (QDoubleSpinBox* num: numAll)
        setFontPointSize(num, pointSize);

    setFontPointSize(labelFeedRate, pointSize);

    for (QRadioButton* radio: radioAll)
        setFontPointSize(radio, pointSize * 0.8);
}

void PultWidget::controlsEnable(bool ena) {
    btnStart->setEnabled(ena);
    btnReverse->setEnabled(ena);
    btnCopy->setEnabled(ena);
    btnSet->setEnabled(ena);
    btnClear->setEnabled(ena);
    btnScaleReset->setEnabled(ena);

    btnRemain->setEnabled(ena && pos_reg_valid && m_remainRequested);

    btnCancel->setEnabled(!ena);
//    btnHold->setEnabled(ena);

    for (QDoubleSpinBox* num: numAll)
        num->setEnabled(ena);

    for (QRadioButton* radio: radioAll)
        radio->setEnabled(ena);
}

void PultWidget::rememberMoveTarget(const CncContext& ctx, int32_t nx, int32_t ny, int32_t nu, int32_t nv)
{
    int64_t target[4];
    target[0] = int64_t(ctx.x()) + nx;
    target[1] = int64_t(ctx.y()) + ny;
    target[2] = int64_t(ctx.u()) + nu;
    target[3] = int64_t(ctx.v()) + nv;

    pos_reg_valid = false;
    m_remainRequested = false;
    btnRemain->setEnabled(false);

    for (int i = 0; i < 4; i++) {
        if (target[i] < INT32_MIN || target[i] > INT32_MAX) {
            // delta is invalid
            return;
        }
    }

    for (int i = 0; i < 4; i++)
        m_moveTarget[i] = int32_t(target[i]);

    pos_reg_valid = true;
}

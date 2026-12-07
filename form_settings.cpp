#include "form_settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace {
QDoubleSpinBox *decimalField(double minimum, double maximum, int decimals, double step,
                             const QString &unit = {}) {
    auto *field = new QDoubleSpinBox;
    field->setDecimals(decimals);
    field->setRange(minimum, maximum);
    field->setSingleStep(step);
    if (!unit.isEmpty())
        field->setSuffix(" " + unit);
    return field;
}

QDoubleSpinBox *accelerationField() {
    auto *field = decimalField(1, 300, 0, 10, QStringLiteral("µm/s²"));
    field->setAccelerated(true);
    field->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);
    return field;
}

QScrollArea *scrollPage(QWidget *page) {
    auto *area = new QScrollArea;
    area->setFrameShape(QFrame::NoFrame);
    area->setWidgetResizable(true);
    area->setWidget(page);
    return area;
}
}

FormSettings::FormSettings(ProgramParam& par, QWidget *parent) : QWidget(parent), par(par) {
    setObjectName(tr("Settings"));
    auto *layout = new QVBoxLayout(this);
#ifdef STONE
    layout->addWidget(scrollPage(createMachinePage()), 1);
#else
    auto *tabs = new QTabWidget;
    tabs->addTab(scrollPage(createMachinePage()), tr("Machine"));
    tabs->addTab(scrollPage(createFeedbackPage()), tr("Gap feedback"));
    layout->addWidget(tabs, 1);
#endif
    layout->addLayout(createButtons());
    init();
}

QWidget *FormSettings::createMachinePage() {
    auto *page = new QWidget;
    auto *columns = new QGridLayout(page);
    columns->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    auto *general = new QGroupBox(tr("General"));
    auto *form = new QFormLayout(general);
    comboLanguage = new QComboBox;
    comboLanguage->addItem(QStringLiteral("English"), int(InterfaceLanguage::ENGLISH));
    comboLanguage->addItem(QStringLiteral("Русский"), int(InterfaceLanguage::RUSSIAN));
    comboLanguage->addItem(QStringLiteral("Deutsch"), int(InterfaceLanguage::GERMAN));
    form->addRow(tr("Language"), comboLanguage);

    numInputLevel = new QSpinBox;
    numInputLevel->setRange(0, UINT16_MAX);
    numInputLevel->setDisplayIntegerBase(16);
    numInputLevel->setPrefix("0x");
    comboInputLevel = new QComboBox;
    comboInputLevel->addItem(tr("Custom"), -1);
    comboInputLevel->addItem(tr("Type 1"), int(CncParam::INPUT_LEVEL_EDM));
    comboInputLevel->addItem(tr("Type 2"), int(CncParam::INPUT_LEVEL_STONE));
    comboInputLevel->addItem(tr("Debug"), int(CncParam::INPUT_LEVEL_DEBUG));
    auto *inputs = new QHBoxLayout;
    inputs->addWidget(numInputLevel);
    inputs->addWidget(comboInputLevel);
    form->addRow(tr("Input polarity"), inputs);

    connect(comboLanguage, &QComboBox::activated, this, [this](int index) {
        auto language = static_cast<InterfaceLanguage>(comboLanguage->itemData(index).toInt());
        ProgramParam::saveInterfaceLanguage(language);
        emit showWarning(tr("Language selection takes effect after restarting the application."));
    });
    connect(comboInputLevel, &QComboBox::activated, this, [this](int index) {
        int mask = comboInputLevel->itemData(index).toInt();
        if (mask >= 0)
            numInputLevel->setValue(mask);
        else
            numInputLevel->setFocus();
    });
    connect(numInputLevel, &QSpinBox::valueChanged, this, [this](int mask) {
        comboInputLevel->setCurrentIndex(std::max(0, comboInputLevel->findData(mask)));
    });

    auto *axes = new QGroupBox(tr("Motor axes"));
    auto *axisGrid = new QGridLayout(axes);
    motorInterface = new QComboBox;
    motorInterface->addItem(tr("Direct phase drive"), false);
    motorInterface->addItem(tr("STEP/DIR drive"), true);
    axisGrid->addWidget(new QLabel(tr("Motor interface")), 0, 0, 1, 2);
    axisGrid->addWidget(motorInterface, 0, 2);
    axisGrid->addWidget(new QLabel(tr("Scale (steps/mm)")), 1, 2);
    axisGrid->addWidget(new QLabel(tr("Axis")), 1, 0);
    axisGrid->addWidget(new QLabel(tr("Reverse")), 1, 1);
    auto addDirection = [this, axisGrid](int row, const QString &axis) {
        axisGrid->addWidget(new QLabel(axis), row, 0);
        auto *reverse = new QCheckBox;
        reverse->setAccessibleName(tr("Reverse motor %1").arg(axis));
        axisGrid->addWidget(reverse, row, 1);
        connect(reverse, &QCheckBox::clicked, this, &FormSettings::saveDirections);
        return reverse;
    };
    checkReverseMotorX = addDirection(2, "X");
    checkReverseMotorY = addDirection(3, "Y");
    auto *swap = new QHBoxLayout;
    checkSwapMotorXY = new QCheckBox(tr("Swap X/Y"));
    swap->addWidget(checkSwapMotorXY);
    connect(checkSwapMotorXY, &QCheckBox::clicked, this, &FormSettings::saveDirections);
    auto addScale = [axisGrid](int row) {
        auto *field = decimalField(CncParam::SCALE_MIN, CncParam::SCALE_MAX, 0, 1);
        axisGrid->addWidget(field, row, 2);
        return field;
    };
    fnumScaleX = addScale(2);
    fnumScaleY = addScale(3);
#ifndef STONE
    checkReverseMotorU = addDirection(4, "U");
    checkReverseMotorV = addDirection(5, "V");
    fnumScaleU = addScale(4);
    fnumScaleV = addScale(5);
    checkSwapMotorUV = new QCheckBox(tr("Swap U/V"));
    swap->addWidget(checkSwapMotorUV);
    connect(checkSwapMotorUV, &QCheckBox::clicked, this, &FormSettings::saveDirections);
#endif
    axisGrid->addLayout(swap, axisGrid->rowCount(), 0, 1, axisGrid->columnCount());

    auto *motion = new QGroupBox(tr("Interpolation"));
    auto *motionForm = new QFormLayout(motion);
    fnumStep = decimalField(CncParam::STEP_MIN, CncParam::STEP_MAX, 3, 0.001, tr("mm"));
    motionForm->addRow(tr("Interpolation step"), fnumStep);
    groupAcc = new QGroupBox(tr("Acceleration control"));
    groupAcc->setCheckable(true);
    auto *acc = new QFormLayout(groupAcc);
    fnumAcc = accelerationField();
    fnumDec = accelerationField();
    acc->addRow(tr("Acceleration"), fnumAcc);
    acc->addRow(tr("Deceleration"), fnumDec);

    auto *left = new QVBoxLayout;
    left->addWidget(general);
    left->addWidget(axes);
    left->addStretch();
    auto *right = new QVBoxLayout;
    right->addWidget(motion);
    right->addWidget(groupAcc);
    groupEnc = new QGroupBox(tr("Linear encoders"));
    groupEnc->setCheckable(true);
    auto *enc = new QGridLayout(groupEnc);
    enc->addWidget(new QLabel(tr("Axis")), 0, 0);
    enc->addWidget(new QLabel(tr("Reverse")), 0, 1);
    enc->addWidget(new QLabel(tr("Scale (steps/mm)")), 0, 2);
    enc->addWidget(new QLabel("X"), 1, 0);
    enc->addWidget(new QLabel("Y"), 2, 0);
    checkReverseEncX = new QCheckBox;
    checkReverseEncY = new QCheckBox;
    checkReverseEncX->setAccessibleName(tr("Reverse encoder X"));
    checkReverseEncY->setAccessibleName(tr("Reverse encoder Y"));
    connect(checkReverseEncX, &QCheckBox::clicked, this, &FormSettings::saveDirections);
    connect(checkReverseEncY, &QCheckBox::clicked, this, &FormSettings::saveDirections);
    enc->addWidget(checkReverseEncX, 1, 1);
    enc->addWidget(checkReverseEncY, 2, 1);
    fnumScaleEncX = decimalField(CncParam::SCALE_ENC_MIN, CncParam::SCALE_ENC_MAX, 0, 1);
    fnumScaleEncY = decimalField(CncParam::SCALE_ENC_MIN, CncParam::SCALE_ENC_MAX, 0, 1);
    enc->addWidget(fnumScaleEncX, 1, 2);
    enc->addWidget(fnumScaleEncY, 2, 2);
    right->addWidget(groupEnc);
    right->addStretch();
    columns->addLayout(left, 0, 0);
    columns->addLayout(right, 0, 1);
    return page;
}

#ifndef STONE
QWidget *FormSettings::createFeedbackPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    groupFeedback = new QGroupBox(tr("Gap feedback"));
    groupFeedback->setCheckable(true);
    layout->addWidget(groupFeedback);
    auto *grid = new QGridLayout(groupFeedback);
    grid->addWidget(new QLabel(tr("Voltage mode")), 0, 0);
    grid->addWidget(new QLabel(tr("Low threshold")), 0, 1);
    grid->addWidget(new QLabel(tr("High threshold")), 0, 2);
    grid->addWidget(new QLabel(tr("High voltage")), 1, 0);
    grid->addWidget(new QLabel(tr("Reduced voltage")), 2, 0);
    const int maxVoltage = int(std::round(cnc_adc_volt_t::maxVolt(0)));
    auto addVoltage = [grid, maxVoltage](int row, int column) {
        auto *field = new QSpinBox;
        field->setRange(0, maxVoltage);
        field->setSuffix(" V");
        grid->addWidget(field, row, column);
        return field;
    };
    numLowThld = addVoltage(1, 1);
    numHighThld = addVoltage(1, 2);
    numLowThld2 = addVoltage(2, 1);
    numHighThld2 = addVoltage(2, 2);
    auto *retract = new QGroupBox(tr("Short-circuit retract"));
    auto *retractForm = new QFormLayout(retract);
    numRbTimeout = new QSpinBox;
    numRbTimeout->setRange(10, 60);
    numRbTimeout->setSuffix(" s");
    fnumRbLength = decimalField(0.100, 0.500, 3, 0.01, tr("mm"));
    fnumRbSpeed = decimalField(0.1, 2, 1, 0.1, tr("mm/min"));
    numRbAttempts = new QSpinBox;
    numRbAttempts->setRange(1, 5);
    retractForm->addRow(tr("Delay"), numRbTimeout);
    retractForm->addRow(tr("Distance"), fnumRbLength);
    retractForm->addRow(tr("Speed"), fnumRbSpeed);
    retractForm->addRow(tr("Attempts"), numRbAttempts);
    grid->addWidget(retract, 3, 0, 1, 3);
    auto *response = new QGroupBox(tr("Response per 100 V"));
    auto *responseForm = new QFormLayout(response);
    fnumFbAcc = accelerationField();
    fnumFbDec = accelerationField();
    responseForm->addRow(tr("Acceleration"), fnumFbAcc);
    responseForm->addRow(tr("Deceleration"), fnumFbDec);
    grid->addWidget(response, 4, 0, 1, 3);
    return page;
}

#endif

void FormSettings::init() {
    comboLanguage->setCurrentIndex(comboLanguage->findData(int(ProgramParam::lang)));
    loadMachineFields();
}

void FormSettings::loadMachineFields() {
    numInputLevel->setValue(CncParam::inputLevel);
    comboInputLevel->setCurrentIndex(std::max(0, comboInputLevel->findData(int(CncParam::inputLevel))));
    checkReverseMotorX->setChecked(CncParam::reverseX);
    checkReverseMotorY->setChecked(CncParam::reverseY);
    checkSwapMotorXY->setChecked(CncParam::swapXY);
    groupAcc->setChecked(CncParam::acc_ena);
    fnumAcc->setValue(CncParam::acc);
    fnumDec->setValue(CncParam::dec);
    motorInterface->setCurrentIndex(motorInterface->findData(CncParam::sdEnable));
    checkReverseEncX->setChecked(CncParam::reverseEncX);
    checkReverseEncY->setChecked(CncParam::reverseEncY);
    groupEnc->setChecked(CncParam::encXY);
    fnumScaleX->setValue(CncParam::scaleX);
    fnumScaleY->setValue(CncParam::scaleY);
    fnumScaleEncX->setValue(CncParam::scaleEncX);
    fnumScaleEncY->setValue(CncParam::scaleEncY);
#ifndef STONE
    checkReverseMotorU->setChecked(CncParam::reverseU);
    checkReverseMotorV->setChecked(CncParam::reverseV);
    checkSwapMotorUV->setChecked(CncParam::swapUV);
    fnumScaleU->setValue(CncParam::scaleU);
    fnumScaleV->setValue(CncParam::scaleV);
    groupFeedback->setChecked(CncParam::fb_ena);
    numLowThld->setValue(int(std::round(CncParam::low_thld[0])));
    numHighThld->setValue(int(std::round(CncParam::high_thld[0])));
    numLowThld2->setValue(int(std::round(CncParam::low_thld[1])));
    numHighThld2->setValue(int(std::round(CncParam::high_thld[1])));
    numRbTimeout->setValue(int(std::round(CncParam::rb_to)));
    numRbAttempts->setValue(CncParam::rb_attempts);
    fnumRbLength->setValue(CncParam::rb_len);
    fnumRbSpeed->setValue(CncParam::rb_speed);
    fnumFbAcc->setValue(CncParam::fb_acc);
    fnumFbDec->setValue(CncParam::fb_dec);
#endif
    fnumStep->setValue(CncParam::step);
}

void FormSettings::reset() {
    ProgramParam::loadDefaultParam();
    ProgramParam::saveInterfaceLanguage(ProgramParam::lang);
    init();
    saveDirections();
}

void FormSettings::saveDirections() {
#ifndef STONE
    ProgramParam::saveMotorDir(checkReverseMotorX->isChecked(), checkReverseMotorY->isChecked(),
                               checkReverseMotorU->isChecked(), checkReverseMotorV->isChecked(),
                               checkSwapMotorXY->isChecked(), checkSwapMotorUV->isChecked(),
                               checkReverseEncX->isChecked(), checkReverseEncY->isChecked());
#else
    ProgramParam::saveMotorDir(checkReverseMotorX->isChecked(), checkReverseMotorY->isChecked(),
                               CncParam::reverseU, CncParam::reverseV, checkSwapMotorXY->isChecked(), CncParam::swapUV,
                               checkReverseEncX->isChecked(), checkReverseEncY->isChecked());
#endif
}

void FormSettings::setFontPointSize(int pointSize) {
    QFont f = font();
    f.setPointSize(pointSize);
    setFont(f);
}

QGridLayout *FormSettings::createButtons() {
    auto *grid = new QGridLayout;
    auto addButton = [grid](int column, const QString &text) {
        auto *button = new QPushButton(text);
        button->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        grid->addWidget(button, 0, column);
        grid->setColumnStretch(column, 1);
        return button;
    };
    auto *home = addButton(0, tr("Home"));
    home->setShortcut(QKeySequence("Alt+H"));
    home->setStatusTip(tr("Open Home") + "   Alt+H");
    connect(home, &QPushButton::clicked, this, [this] {
        emit showInfo(QString());
        emit homePageClicked();
    });
    auto *read = addButton(1, tr("Read"));
    read->setStatusTip(tr("Read settings from the controller"));
    connect(read, &QPushButton::clicked, this, &FormSettings::readSettings);
    auto *write = addButton(2, tr("Write"));
    write->setStatusTip(tr("Write settings to the controller"));
    connect(write, &QPushButton::clicked, this, &FormSettings::writeSettings);
    auto *defaults = addButton(3, tr("Default"));
    defaults->setStatusTip(tr("Restore default settings"));
    connect(defaults, &QPushButton::clicked, this, &FormSettings::reset);
    for (int column = 4; column < 13; ++column)
        addButton(column, QString())->setEnabled(false);
    auto *help = addButton(13, tr("Help"));
    help->setShortcut(QKeySequence::HelpContents);
    help->setStatusTip(tr("Open Help") + "   F1");
    connect(help, &QPushButton::clicked, this, [this] { emit helpPageClicked("settings.html"); });
    return grid;
}

void FormSettings::readSettings() {
    uint16_t mask;
    bool sdOutput, stepDir, revX, revY, revU, revV, swapXY, swapUV, revEncX, revEncY;
    bool accelerationEnabled, encodersEnabled;
    double acceleration, deceleration;
    float step, scaleX, scaleY, scaleU, scaleV, encScaleX, encScaleY;

    if (!par.cnc.readSettings(mask, sdOutput, stepDir, revX, revY, revU, revV, swapXY, swapUV,
                              revEncX, revEncY, accelerationEnabled, acceleration, deceleration)
        || !par.cnc.readStep(step, scaleX, scaleY, scaleU, scaleV, encScaleX, encScaleY, encodersEnabled)) {
        emit showError(tr("Could not read settings"));
        return;
    }
#ifndef STONE
    bool feedbackEnabled;
    uint32_t attempts;
    double timeout, length, speed, fbAcc, fbDec;
    // The reduced-voltage thresholds are stored on the PC and sent through G-code.
    double low[2] = {0, CncParam::low_thld[1]};
    double high[2] = {0, CncParam::high_thld[1]};
    if (!par.cnc.readFeedback(feedbackEnabled, low[0], high[0], timeout, attempts, length, speed, fbAcc, fbDec)) {
        emit showError(tr("Could not read gap feedback settings"));
        return;
    }
    ProgramParam::saveFeedbackParam(feedbackEnabled, low, high, timeout, attempts, length, speed);
    ProgramParam::saveFeedbackAcceleration(fbAcc, fbDec);
#endif
    ProgramParam::saveInputLevel(mask);
    ProgramParam::saveStepDir(stepDir);
    ProgramParam::saveMotorDir(revX, revY, revU, revV, swapXY, swapUV, revEncX, revEncY);
    ProgramParam::saveAcceleration(accelerationEnabled, acceleration, deceleration);
    ProgramParam::saveStep(step, scaleX, scaleY, scaleU, scaleV, encScaleX, encScaleY, encodersEnabled);
    loadMachineFields();
    emit showInfo(tr("Settings read"));
}

void FormSettings::writeSettings() {
    const bool stepDir = motorInterface->currentData().toBool();
    const bool encodersEnabled = groupEnc->isChecked();
#ifdef STONE
    // U/V occupy fields in the common controller packet, even on an XY machine.
    const bool revU = CncParam::reverseU, revV = CncParam::reverseV, swapUV = CncParam::swapUV;
    const float scaleU = CncParam::scaleU, scaleV = CncParam::scaleV;
#else
    const bool revU = checkReverseMotorU->isChecked(), revV = checkReverseMotorV->isChecked();
    const bool swapUV = checkSwapMotorUV->isChecked();
    const float scaleU = fnumScaleU->value(), scaleV = fnumScaleV->value();
#endif
    if (!par.cnc.writeSettings(static_cast<uint16_t>(numInputLevel->value()), stepDir, stepDir,
                               checkReverseMotorX->isChecked(), checkReverseMotorY->isChecked(), revU, revV,
                               checkSwapMotorXY->isChecked(), swapUV, checkReverseEncX->isChecked(),
                               checkReverseEncY->isChecked(), groupAcc->isChecked(), fnumAcc->value(), fnumDec->value())) {
        emit showError(tr("Could not write settings"));
        return;
    }

#ifndef STONE
    QSpinBox *lower[] = {numLowThld, numLowThld2};
    QSpinBox *upper[] = {numHighThld, numHighThld2};
    double low[2], high[2];
    for (int i = 0; i < 2; ++i) {
        upper[i]->setValue(std::max(lower[i]->value(), upper[i]->value()));
        low[i] = lower[i]->value();
        high[i] = upper[i]->value();
    }
    if (!par.cnc.writeFeedback(groupFeedback->isChecked(), low[0], high[0], numRbTimeout->value(),
                               numRbAttempts->value(), fnumRbLength->value(), fnumRbSpeed->value(),
                               fnumFbAcc->value(), fnumFbDec->value())) {
        emit showError(tr("Could not write gap feedback settings"));
        return;
    }
    ProgramParam::saveFeedbackParam(groupFeedback->isChecked(), low, high, numRbTimeout->value(),
                                    numRbAttempts->value(), fnumRbLength->value(), fnumRbSpeed->value());
#endif

    if (!par.cnc.writeStep(fnumStep->value(), fnumScaleX->value(), fnumScaleY->value(),
                           scaleU, scaleV, fnumScaleEncX->value(), fnumScaleEncY->value(), encodersEnabled)) {
        emit showError(tr("Could not write axis settings"));
        return;
    }
#ifdef STONE
    const bool enabled = par.cnc.writeSemaphoreCncEnable(true);
#else
    const bool enabled = par.cnc.writeCncEnable(true);
#endif
    if (!enabled) {
        emit showError(tr("Could not enable the controller"));
        return;
    }
    readSettings();
}

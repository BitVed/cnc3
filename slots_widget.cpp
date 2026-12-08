#include "slots_widget.h"

#include <QVBoxLayout>
#include <QGridLayout>
#include <QMessageBox>

#include "contour_pass.h"
#include "wire_cut.h"
#include "aux_items.h"

SlotsWidget::SlotsWidget(ProgramParam& par, QWidget *parent) : QWidget(parent), par(par) {
    labelTitle = new QLabel(R"(<h1>)" + tr("Slots") + R"(</h1>)");
    labelWireD = new QLabel(tr("Wire diameter"));
    labelDepth = new QLabel(tr("Slot depth") + ", " + tr("signed"));
    labelStep = new QLabel(tr("Part thickness") + ", " + tr("signed"));
    labelSlotsNum = new QLabel(tr("Number of slots"));
    labelSpeed = new QLabel(tr("Cut feed rate"));
    labelRollVel = new QLabel(tr("Cut wire speed"));
    labelIdleSpeed = new QLabel(tr("Return feed rate"));
    labelIdleRollVel = new QLabel(tr("Return wire speed"));

    fnumWireD = new QDoubleSpinBox;
    labelWireD->setBuddy(fnumWireD);
    fnumWireD->setSuffix(" " + tr("mm"));
    fnumWireD->setDecimals(3);
    fnumWireD->setSingleStep(0.001);
    fnumWireD->setRange(0, 3);    
    fnumWireD->setAccelerated(true);
    fnumWireD->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);

    fnumDepth = new QDoubleSpinBox;
    labelDepth->setBuddy(fnumDepth);
    fnumDepth->setSuffix(" " + tr("mm"));
    fnumDepth->setDecimals(3);
    fnumDepth->setSingleStep(0.001);
    fnumDepth->setRange(-1000, 1000);
    fnumDepth->setAccelerated(true);
    fnumDepth->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);

    fnumStep = new QDoubleSpinBox;
    labelStep->setBuddy(fnumStep);
    fnumStep->setSuffix(" " + tr("mm"));
    fnumStep->setDecimals(3);
    fnumStep->setSingleStep(0.001);
    fnumStep->setRange(-1000, 1000);
    fnumStep->setAccelerated(true);
    fnumStep->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);

    numSlotsNum = new QSpinBox;
    labelSlotsNum->setBuddy(numSlotsNum);
    numSlotsNum->setRange(1, 1000);
    numSlotsNum->setAccelerated(true);
    numSlotsNum->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);

    fnumSpeed = new QDoubleSpinBox;
    labelSpeed->setBuddy(fnumSpeed);
    fnumSpeed->setSuffix(" " + tr("mm/min"));
    fnumSpeed->setDecimals(1);
    fnumSpeed->setSingleStep(0.1);
    fnumSpeed->setRange(0.1, cnc_param::SPEED_MAX);
    fnumSpeed->setAccelerated(true);
    fnumSpeed->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);

    fnumIdleSpeed = new QDoubleSpinBox;
    labelIdleSpeed->setBuddy(fnumIdleSpeed);
    fnumIdleSpeed->setSuffix(" " + tr("mm/min"));
    fnumIdleSpeed->setDecimals(1);
    fnumIdleSpeed->setSingleStep(0.1);
    fnumIdleSpeed->setRange(0.1, cnc_param::SPEED_MAX);
    fnumIdleSpeed->setAccelerated(true);
    fnumIdleSpeed->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);

    numRollVel = new QSpinBox;
    labelRollVel->setBuddy(numRollVel);
    numRollVel->setRange(cnc_param::ROLL_MIN, cnc_param::ROLL_MAX);

    numIdleRollVel = new QSpinBox;
    labelIdleRollVel->setBuddy(numIdleRollVel);
    numIdleRollVel->setRange(cnc_param::ROLL_MIN, cnc_param::ROLL_MAX);

    checkPause = new QCheckBox(tr("Pause"));
    numPause = new QSpinBox;
    numPause->setSuffix(" " + tr("s"));
    numPause->setRange(1, 600);
    numPause->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    groupAxis = new QGroupBox(tr("Slot Axis"));
    radioX = new QRadioButton("X");
    radioY = new QRadioButton("Y");
    {
        QHBoxLayout* hbox = new QHBoxLayout;
        hbox->addWidget(radioX);
        hbox->addWidget(radioY);
        groupAxis->setLayout(hbox);
    }

    //
    btnUndo = new QPushButton(tr("Undo"));
    btnUndo->setStatusTip(tr("Restore previous values"));

    btnReset = new QPushButton(tr("Reset"));
    btnReset->setStatusTip(tr("Restore defaults"));

    btnGen = new QPushButton(tr("Generate"));
    btnGen->setStatusTip(tr("Generate G-code"));

    auto *geometryGroup = new QGroupBox(tr("Geometry"));
    auto *geometry = new QGridLayout(geometryGroup);
    geometry->addWidget(labelWireD, 0, 0);
    geometry->addWidget(fnumWireD, 0, 1);
    geometry->addWidget(labelDepth, 1, 0);
    geometry->addWidget(fnumDepth, 1, 1);
    geometry->addWidget(labelStep, 2, 0);
    geometry->addWidget(fnumStep, 2, 1);
    geometry->addWidget(labelSlotsNum, 3, 0);
    geometry->addWidget(numSlotsNum, 3, 1);
    geometry->addWidget(groupAxis, 4, 0, 1, 2, Qt::AlignLeft);

    auto *cutGroup = new QGroupBox(tr("	Cutting settings"));
    auto *cut = new QGridLayout(cutGroup);
    cut->addWidget(labelSpeed, 0, 0);
    cut->addWidget(fnumSpeed, 0, 1);
    cut->addWidget(labelRollVel, 1, 0);
    cut->addWidget(numRollVel, 1, 1);
    cut->addWidget(labelIdleSpeed, 2, 0);
    cut->addWidget(fnumIdleSpeed, 2, 1);
    cut->addWidget(labelIdleRollVel, 3, 0);
    cut->addWidget(numIdleRollVel, 3, 1);
    cut->addWidget(checkPause, 4, 0);
    cut->addWidget(numPause, 4, 1, Qt::AlignLeft);

    auto *actions = new QHBoxLayout;
    actions->addWidget(btnReset);
    actions->addWidget(btnUndo);
    actions->addStretch();
    actions->addWidget(btnGen);

    auto *layout = new QGridLayout(this);
    layout->addWidget(labelTitle, 0, 0, 1, 2, Qt::AlignLeft);
    layout->addWidget(geometryGroup, 1, 0, Qt::AlignTop);
    layout->addWidget(cutGroup, 1, 1, Qt::AlignTop);
    layout->addLayout(actions, 2, 0, 1, 2);
    layout->setColumnStretch(2, 1);
    layout->setRowStretch(3, 1);

    connect(btnUndo, &QPushButton::clicked, this, &SlotsWidget::onUndo);
    connect(btnReset, &QPushButton::clicked, this, &SlotsWidget::onReset);
    connect(btnGen, &QPushButton::clicked, this, &SlotsWidget::onGenerate);

    connect(checkPause, &QCheckBox::clicked, this, [&](bool checked) {
        numPause->setEnabled(checked);
    });

    onUndo();

    widgets = {
        labelTitle, labelWireD, labelDepth, labelStep, labelSlotsNum, labelSpeed, labelIdleSpeed, labelRollVel, labelIdleRollVel,
        fnumWireD, fnumStep, fnumDepth, fnumSpeed, fnumIdleSpeed,
        numSlotsNum, numRollVel, numIdleRollVel, numPause,
        checkPause,
        geometryGroup, cutGroup, groupAxis,
        radioX, radioY,
        btnReset, btnUndo, btnGen
    };
}

void SlotsWidget::init() {
    fnumWireD->setValue(par.m_comb.wireD);
    fnumDepth->setValue(par.m_comb.depth);
    fnumStep->setValue(par.m_comb.step);
    numSlotsNum->setValue(par.m_comb.slots_num);

    fnumSpeed->setValue(par.m_comb.speed);
    fnumIdleSpeed->setValue(par.m_comb.speed_idle);

    numRollVel->setValue(par.m_comb.roll_vel);
    numIdleRollVel->setValue(par.m_comb.roll_vel_idle);

    checkPause->setChecked(par.m_comb.pause_ena);
    numPause->setEnabled(par.m_comb.pause_ena);
    numPause->setValue(par.m_comb.pause);

    if (par.m_comb.axis == AXIS::AXIS_Y)
        radioY->click();
    else
        radioX->click();
}

// slots is a reserved name
comb_t SlotsWidget::comb() const {
    comb_t res;
    res.slots_num       = numSlotsNum->value();

    res.roll_vel        = numRollVel->value();
    res.roll_vel_idle   = numIdleRollVel->value();

    res.wireD       = fnumWireD->value();
    res.depth       = fnumDepth->value();
    res.step        = fnumStep->value();

    res.speed       = fnumSpeed->value();
    res.speed_idle  = fnumIdleSpeed->value();

    res.pause_ena   = checkPause->isChecked();
    res.pause       = numPause->value();

    res.axis        = radioY->isChecked() ? AXIS::AXIS_Y : AXIS::AXIS_X;

    return res;
}

void SlotsWidget::onUndo() {
    comb_t comb;
    par.loadComb(comb);
    init();
}

void SlotsWidget::onReset() {
    par.m_comb = comb_t();
    init();
}

void SlotsWidget::onGenerate() {
    btnGen->blockSignals(true);
    btnGen->setEnabled(false);

    try {
        Contour bot;
        par.saveComb( comb() );
        init();

        bot.generate(par.m_comb);

        par.contours.clear();
        par.contours.new_back();
        par.contours.back()->setBot(bot);

        ContourPair* pair = par.contours.front();
        std::deque<ContourPair> ar;
        ar.push_back(*pair);

        // if (par.gcode.generate(par.cutParam, ar, CncParam()) ) {
        //     par.gcodeText = par.gcode.toText().c_str();
        //     par.gcodeSettings = par.gcode.getSettings();

        //     if (!par.gcode.empty()) {
        //         par.cutParam = cut_t();
        //         par.cutParam.offsets[0].offset = 0;
        //         par.cutParam.offset_ena = false;

        //         emit clicked();
        //     }
        // }

        cut_t cut;
        cut.offsets[0].offset = 0;
        cut.offset_ena = false;

        if (par.gcode.generate(cut, ar, CncParam())) {
            par.gcodeText = par.gcode.toText().c_str();
            par.gcodeSettings = par.gcode.getSettings();

            if (!par.gcode.empty()) {
                par.cutParam = cut;

                emit clicked();
            }
        }
    } catch(const std::exception& ex) {
        qDebug("CombWidget::onGenerate>>%s", ex.what());
        QMessageBox::critical(this, tr("Could not generate slots"), ex.what());
    } catch(...) {
        qDebug("CombWidget::onGenerate>>%s", std::exception().what());
        QMessageBox::critical(this, tr("Could not generate slots"), std::exception().what());
    }

    btnGen->setEnabled(true);
    btnGen->blockSignals(false);
}

void SlotsWidget::setFontPointSize(QWidget *w, int pointSize) {
    QFont font = w->font();
    font.setPointSize(pointSize);
    w->setFont(font);
}

void SlotsWidget::setFontPointSize(int pointSize) {
    for (QWidget* w: widgets)
        setFontPointSize(w, pointSize);
}

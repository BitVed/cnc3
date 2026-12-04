#include "form_passes_stone.h"
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QMessageBox>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <algorithm>
#include <cmath>

namespace {

QDoubleSpinBox* makeDoubleSpin(double minimum, double maximum,
                               int decimals, double step,
                               const QString& suffix) {
    auto* spin = new QDoubleSpinBox;
    spin->setDecimals(decimals);
    spin->setRange(minimum, maximum);
    spin->setSingleStep(step);
    spin->setSuffix(suffix);
    spin->setAccelerated(true);
    spin->setStepType(QAbstractSpinBox::AdaptiveDecimalStepType);
    spin->setAlignment(Qt::AlignRight);
    spin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return spin;
}

QFrame* separator() {
    auto* line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Plain);
    return line;
}

void addHeading(QVBoxLayout* layout, QLabel* label) {
    QFont font = label->font();
    font.setBold(true);
    label->setFont(font);
    layout->addWidget(label);
}

} // namespace

FormPassesStone::FormPassesStone(ProgramParam& par, QWidget* parent)
    : QWidget(parent), par(par) {
    setObjectName(tr("Cutting settings"));

    labelTitle = new QLabel(tr("Cutting settings"));
    QFont titleFont = labelTitle->font();
    titleFont.setBold(true);
    labelTitle->setFont(titleFont);
    labelTitle->setAlignment(Qt::AlignHCenter | Qt::AlignVCenter);
    titleFont.setPointSize(titleFont.pointSize() + 6);
    labelTitle->setFont(titleFont);

    createPasses();
    createButtons();

    // Only the settings area scrolls on small screens or with large fonts.
    // The title and all 14 physical-key buttons remain outside the scroll area.
    auto* cards = new QWidget;
    cards->setLayout(gridPasses);
    cards->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    // Center the three groups within the existing full-screen window.
    // The title and physical button strip remain in their original locations.
    auto* row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->addStretch(1);
    row->addWidget(cards, 8);
    row->addStretch(1);

    auto* contents = new QWidget;
    auto* settingsLayout = new QVBoxLayout(contents);
    settingsLayout->setContentsMargins(12, 12, 12, 12);
    settingsLayout->addStretch(1);
    settingsLayout->addLayout(row);
    settingsLayout->addStretch(1);
    settingsLayout->setSizeConstraint(QLayout::SetMinimumSize);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setWidget(contents);

    mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(labelTitle);
    mainLayout->addWidget(scroll, 1);
    mainLayout->addLayout(gridButtons);

    init();
}

void FormPassesStone::createPasses() {
    // First column: geometric offsets and future wire backlash compensation.
    labelWireOffset = new QLabel(tr("Wire Offset"));
    inputWireOffset = makeDoubleSpin(0, 3, 3, 0.001, " " + tr("mm"));
    labelWireOffset->setBuddy(inputWireOffset);
    checkOffset = new QCheckBox;
    checkOffset->setAccessibleName(tr("Wire Offset"));
    radioLeftSide = new QRadioButton(tr("Left Offset"));
    radioRightSide = new QRadioButton(tr("Right Offset"));

    groupOffset = new QGroupBox;
    groupOffset->setFlat(true);
    auto* offsetLayout = new QGridLayout(groupOffset);
    offsetLayout->setContentsMargins(0, 0, 0, 0);
    offsetLayout->addWidget(checkOffset, 0, 0);
    offsetLayout->addWidget(inputWireOffset, 0, 1, 1, 2);
    offsetLayout->addWidget(radioLeftSide, 1, 1);
    offsetLayout->addWidget(radioRightSide, 1, 2);
    offsetLayout->setColumnStretch(1, 1);
    offsetLayout->setColumnStretch(2, 1);

    labelAuxOffset = new QLabel(tr("Additional Offset"));
    inputAuxOffset = makeDoubleSpin(0, 1000, 3, 1, " " + tr("mm"));
    labelAuxOffset->setBuddy(inputAuxOffset);
    checkAuxOffset = new QCheckBox;
    checkAuxOffset->setAccessibleName(tr("Additional Offset"));
    radioLeftAux = new QRadioButton(tr("Left Offset"));
    radioRightAux = new QRadioButton(tr("Right Offset"));

    groupAuxOffset = new QGroupBox;
    groupAuxOffset->setFlat(true);
    auto* auxLayout = new QGridLayout(groupAuxOffset);
    auxLayout->setContentsMargins(0, 0, 0, 0);
    auxLayout->addWidget(checkAuxOffset, 0, 0);
    auxLayout->addWidget(inputAuxOffset, 0, 1, 1, 2);
    auxLayout->addWidget(radioLeftAux, 1, 1);
    auxLayout->addWidget(radioRightAux, 1, 2);
    auxLayout->setColumnStretch(1, 1);
    auxLayout->setColumnStretch(2, 1);

    checkWireBacklash = new QCheckBox(tr("Backlash Enable"));
    labelWireBacklash = new QLabel(tr("Wire Backlash (Y)"));
    inputWireBacklash = makeDoubleSpin(0, cut_t::WIRE_BACKLASH_MAX,
                                      3, 0.001, " " + tr("mm"));
    labelWireBacklash->setBuddy(inputWireBacklash);
    labelBacklashStatus = new QLabel(tr("Firmware support required"));
    labelBacklashStatus->setWordWrap(true);
    auto* backlashGroup = new QGroupBox;
    auto* backlashLayout = new QGridLayout(backlashGroup);
    backlashLayout->addWidget(checkWireBacklash, 0, 0, 1, 2);
    backlashLayout->addWidget(labelWireBacklash, 1, 0);
    backlashLayout->addWidget(inputWireBacklash, 1, 1);
    backlashLayout->addWidget(labelBacklashStatus, 2, 0, 1, 2);

    groupCompensation = new QGroupBox(tr("Contour compensation"));
    auto* compensationLayout = new QVBoxLayout(groupCompensation);
    addHeading(compensationLayout, labelWireOffset);
    compensationLayout->addWidget(groupOffset);
    compensationLayout->addWidget(separator());
    addHeading(compensationLayout, labelAuxOffset);
    compensationLayout->addWidget(groupAuxOffset);
    compensationLayout->addWidget(backlashGroup);
    compensationLayout->addStretch(1);

    // Second column: tab and overcut.
    labelTab = new QLabel(tr("Tab width"));
    inputTab = makeDoubleSpin(0, 100, 1, 1, " " + tr("mm"));
    labelTab->setBuddy(inputTab);
    radioTabNone = new QRadioButton(tr("None"));
    radioTabLength = new QRadioButton(tr("Length"));
    radioTabLast = new QRadioButton(tr("Last segment"));
    groupTab = new QGroupBox;
    groupTab->setFlat(true);
    auto* tabLayout = new QGridLayout(groupTab);
    tabLayout->setContentsMargins(0, 0, 0, 0);
    tabLayout->addWidget(radioTabNone, 0, 0, 1, 2);
    tabLayout->addWidget(radioTabLength, 1, 0);
    tabLayout->addWidget(inputTab, 1, 1);
    tabLayout->addWidget(radioTabLast, 2, 0, 1, 2);
    tabLayout->setColumnStretch(1, 1);

    checkTabPause = new QCheckBox(tr("Tab Pause"));
    // Retain original behavior: Tab Pause follows the tab selection.
    checkTabPause->setEnabled(false);
    labelOvercut = new QLabel(tr("Overcut"));
    inputOvercut = makeDoubleSpin(0, 100, 1, 1, " " + tr("mm"));
    labelOvercut->setBuddy(inputOvercut);

    groupFinishing = new QGroupBox(tr("Tab and overcut"));
    auto* finishingLayout = new QVBoxLayout(groupFinishing);
    addHeading(finishingLayout, labelTab);
    finishingLayout->addWidget(groupTab);
    finishingLayout->addWidget(checkTabPause);
    finishingLayout->addWidget(separator());
    addHeading(finishingLayout, labelOvercut);
    finishingLayout->addWidget(inputOvercut);
    finishingLayout->addStretch(1);

    // Third column: feed and segment pause.
    labelSpeed = new QLabel(tr("Cutting Speed"));
    inputSpeed = makeDoubleSpin(0.1, 18, 1, 0.1, " " + tr("mm/min"));
    labelSpeed->setBuddy(inputSpeed);
    inputSpeed->setStyleSheet(QStringLiteral(
        "QDoubleSpinBox { background: #233849; color: #7ce7d6; "
        "font-weight: bold; }"));
    checkSegmentPause = new QCheckBox(tr("Add a pause after each segment"));
    inputSegmentPause = new QSpinBox;
    inputSegmentPause->setSuffix(" " + tr("sec"));
    inputSegmentPause->setRange(1, 600);
    inputSegmentPause->setAlignment(Qt::AlignRight);
    inputSegmentPause->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    groupCutting = new QGroupBox(tr("Cutting parameters"));
    auto* cuttingLayout = new QVBoxLayout(groupCutting);
    addHeading(cuttingLayout, labelSpeed);
    cuttingLayout->addWidget(inputSpeed);
    cuttingLayout->addWidget(separator());
    cuttingLayout->addWidget(checkSegmentPause);
    cuttingLayout->addWidget(inputSegmentPause);
    cuttingLayout->addStretch(1);

    gridPasses = new QGridLayout;
    gridPasses->addWidget(groupCompensation, 0, 0);
    gridPasses->addWidget(groupFinishing, 0, 1);
    gridPasses->addWidget(groupCutting, 0, 2);
    gridPasses->setColumnStretch(0, 11);
    gridPasses->setColumnStretch(1, 10);
    gridPasses->setColumnStretch(2, 10);
    gridPasses->setContentsMargins(0, 0, 0, 0);
    gridPasses->setHorizontalSpacing(16);
    gridPasses->setSizeConstraint(QLayout::SetMinimumSize);

    controls = {labelWireOffset, labelAuxOffset, labelWireBacklash,
                labelBacklashStatus, labelTab, labelOvercut, labelSpeed,
                groupCompensation, groupFinishing, groupCutting,
                checkOffset, checkAuxOffset, checkWireBacklash,
                checkTabPause, checkSegmentPause,
                inputWireOffset, inputAuxOffset, inputWireBacklash,
                inputTab, inputOvercut, inputSpeed, inputSegmentPause,
                radioLeftSide, radioRightSide, radioLeftAux, radioRightAux,
                radioTabNone, radioTabLength, radioTabLast};

    connect(checkAuxOffset, &QCheckBox::clicked, this, [this](bool checked) {
        par.cutParam.aux_offset_ena = checked;
        par.cutParam.aux_offset = checked ? inputAuxOffset->value() : 0.0;
        inputAuxOffset->setEnabled(checked);
        radioLeftAux->setEnabled(checked);
        radioRightAux->setEnabled(checked);
    });
    connect(inputAuxOffset, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double value) { par.cutParam.aux_offset = value; });
    connect(radioLeftAux, &QRadioButton::clicked, this, [this] {
        par.cutParam.aux_offset_side = ProgramParam::swapXY ? OFFSET_SIDE::RIGHT : OFFSET_SIDE::LEFT;
    });
    connect(radioRightAux, &QRadioButton::clicked, this, [this] {
        par.cutParam.aux_offset_side = ProgramParam::swapXY ? OFFSET_SIDE::LEFT : OFFSET_SIDE::RIGHT;
    });

    connect(checkOffset, &QCheckBox::clicked, this, [this](bool checked) {
        par.cutParam.offset_ena = checked;
        for (offset_t& o : par.cutParam.offsets)
            o.offset = checked ? inputWireOffset->value() : 0.0;
        inputWireOffset->setEnabled(checked);
        radioLeftSide->setEnabled(checked);
        radioRightSide->setEnabled(checked);
    });
    connect(inputWireOffset, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double value) {
        par.cutParam.offsets[0].offset = value;
        par.cutParam.tab_offset.offset = value;
    });
    connect(radioLeftSide, &QRadioButton::clicked, this, [this] {
        par.cutParam.offset_side = ProgramParam::swapXY ? OFFSET_SIDE::RIGHT : OFFSET_SIDE::LEFT;
    });
    connect(radioRightSide, &QRadioButton::clicked, this, [this] {
        par.cutParam.offset_side = ProgramParam::swapXY ? OFFSET_SIDE::LEFT : OFFSET_SIDE::RIGHT;
    });

    connect(checkWireBacklash, &QCheckBox::clicked, this, [this](bool checked) {
        par.cutParam.wire_backlash_ena = BACKLASH_SUPPORTED && checked;
        updateBacklashControls();
    });
    connect(inputWireBacklash, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double value) { par.cutParam.wire_backlash = value; });

    connect(inputOvercut, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double value) { par.cutParam.overcut = value; });
    connect(radioTabNone, &QRadioButton::clicked, this, [this] {
        par.cutParam.tab = 0;
        par.cutParam.tab_seg = 0;
        par.cutParam.tab_pause = false;
        inputTab->setEnabled(false);
        checkTabPause->setChecked(false);
    });
    connect(radioTabLength, &QRadioButton::clicked, this, [this] {
        par.cutParam.tab = inputTab->value();
        par.cutParam.tab_seg = 0;
        par.cutParam.tab_pause = true;
        inputTab->setEnabled(true);
        checkTabPause->setChecked(true);
    });
    connect(radioTabLast, &QRadioButton::clicked, this, [this] {
        par.cutParam.tab = 0;
        par.cutParam.tab_seg = 1;
        par.cutParam.tab_pause = true;
        inputTab->setEnabled(false);
        checkTabPause->setChecked(true);
    });
    connect(inputTab, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double value) { par.cutParam.tab = value; });
    connect(checkTabPause, &QCheckBox::clicked, this, [this](bool checked) {
        par.cutParam.tab_pause = checked;
    });

    par.cutParam.pump_delay = 0;
    par.cutParam.pump_pause = false;
    connect(inputSpeed, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double value) { par.cutParam.feed_rate = value; });
    connect(checkSegmentPause, &QCheckBox::clicked, this, [this](bool checked) {
        par.cutParam.seg_pause = checked ? inputSegmentPause->value() : 0;
        inputSegmentPause->setEnabled(checked);
    });
    connect(inputSegmentPause, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int value) {
        if (checkSegmentPause->isChecked())
            par.cutParam.seg_pause = uint16_t(value);
    });
}

void FormPassesStone::updateBacklashControls() {
    // A saved setting must not enable an unsupported function.
    if (!BACKLASH_SUPPORTED)
        par.cutParam.wire_backlash_ena = false;

    const QSignalBlocker blocker(checkWireBacklash);
    checkWireBacklash->setChecked(par.cutParam.wire_backlash_ena);
    checkWireBacklash->setEnabled(BACKLASH_SUPPORTED);
    const bool enabled = BACKLASH_SUPPORTED && par.cutParam.wire_backlash_ena;
    inputWireBacklash->setEnabled(enabled);
    labelWireBacklash->setEnabled(enabled);
    labelBacklashStatus->setVisible(!BACKLASH_SUPPORTED);
}

void FormPassesStone::init(bool /*uv_ena*/) {
    // Refresh widgets without writing partially initialized values back to cut_t.
    const QSignalBlocker b1(inputWireOffset), b2(inputAuxOffset), b3(inputTab),
                         b4(inputOvercut), b5(inputSpeed), b6(inputSegmentPause),
                         b7(inputWireBacklash);

    checkOffset->setChecked(par.cutParam.offset_ena);
    inputWireOffset->setValue(par.cutParam.offsets[0].offset);
    inputWireOffset->setEnabled(par.cutParam.offset_ena);
    if (!par.cutParam.offset_ena)
        par.cutParam.offsets[0].offset = 0;

    const bool left = ProgramParam::swapXY
        ? par.cutParam.offset_side == OFFSET_SIDE::RIGHT
        : par.cutParam.offset_side == OFFSET_SIDE::LEFT;
    radioLeftSide->setChecked(left);
    radioRightSide->setChecked(!left);
    radioLeftSide->setEnabled(par.cutParam.offset_ena);
    radioRightSide->setEnabled(par.cutParam.offset_ena);

    checkAuxOffset->setChecked(par.cutParam.aux_offset_ena);
    inputAuxOffset->setValue(par.cutParam.aux_offset);
    inputAuxOffset->setEnabled(par.cutParam.aux_offset_ena);
    if (!par.cutParam.aux_offset_ena)
        par.cutParam.aux_offset = 0;

    const bool auxLeft = ProgramParam::swapXY
        ? par.cutParam.aux_offset_side == OFFSET_SIDE::RIGHT
        : par.cutParam.aux_offset_side == OFFSET_SIDE::LEFT;
    radioLeftAux->setChecked(auxLeft);
    radioRightAux->setChecked(!auxLeft);
    radioLeftAux->setEnabled(par.cutParam.aux_offset_ena);
    radioRightAux->setEnabled(par.cutParam.aux_offset_ena);

    // Display the stored value, but never activate it on unsupported firmware.
    inputWireBacklash->setValue(par.cutParam.wire_backlash);
    updateBacklashControls();

    inputOvercut->setValue(par.cutParam.overcut);
    inputTab->setEnabled(false);
    inputTab->setValue(par.cutParam.tab);
    if (par.cutParam.tab_pause) {
        if (par.cutParam.tab_seg)
            radioTabLast->setChecked(true);
        else {
            radioTabLength->setChecked(true);
            inputTab->setEnabled(true);
        }
        checkTabPause->setChecked(true);
    } else {
        radioTabNone->setChecked(true);
        checkTabPause->setChecked(false);
    }

    inputSpeed->setValue(par.cutParam.feed_rate);
    const bool pause = par.cutParam.seg_pause != 0;
    checkSegmentPause->setChecked(pause);
    inputSegmentPause->setValue(pause ? par.cutParam.seg_pause : 30);
    inputSegmentPause->setEnabled(pause);
}

void FormPassesStone::on_btnOpen_clicked() {
    QDir dir(par.projDir);
    if (!dir.exists()) {
        par.projDir = QDir::homePath() + par.projDirDefault;
        dir = QDir(par.projDir);
        if (!dir.exists() && !dir.mkpath("."))
            par.projDir.clear();
    }

    QString selectedFilter = tr("Cutting settings files") + " (*.xpar *.XPAR)";
    const QString new_filePath = QFileDialog::getOpenFileName(
        this, tr("Open cutting settings file"), par.projDir + "/" + par.parFileName,
        selectedFilter + ";;" + tr("All files") + " (*)", &selectedFilter);
    if (new_filePath.isEmpty())
        return;

    QFile file(new_filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, tr("Cutting settings: Open file error"), file.errorString());
        return;
    }

    QXmlStreamReader xml(&file);
    // Read a copy so a failed load cannot partially overwrite active settings.
    cut_t settings = par.cutParam;
    if (!settings.read(xml) || xml.hasError() || settings.offsets.empty()) {
        QMessageBox::critical(this, tr("Cutting settings: Parse file error"),
                              xml.hasError() ? xml.errorString() : tr("Invalid cutting settings"));
        return;
    }
    if (!BACKLASH_SUPPORTED)
        settings.wire_backlash_ena = false;
    par.cutParam = settings;
    QFileInfo fInfo(new_filePath);
    par.projDir = fInfo.dir().path();
    par.parFileName = fInfo.fileName();
    init();
}

void FormPassesStone::on_btnSave_clicked() {
    if (par.projDir.isEmpty() || par.parFileName.isEmpty()) {
        on_btnSaveAs_clicked();
        return;
    }
    updateBacklashControls();
    QFile file(par.projDir + "/" + par.parFileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, tr("Cutting settings: Save file error"), file.errorString());
        return;
    }
    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement("param");
    par.cutParam.write(xml);
    xml.writeEndElement();
    xml.writeEndDocument();
}

void FormPassesStone::on_btnSaveAs_clicked() {
    QDir dir(par.projDir);
    if (!dir.exists()) {
        par.projDir = QDir::homePath() + par.projDirDefault;
        dir = QDir(par.projDir);
        if (!dir.exists() && !dir.mkpath("."))
            par.projDir.clear();
    }
    const QString new_filePath = QFileDialog::getSaveFileName(
        this, tr("Save cutting settings"), par.projDir + "/" + par.parFileName,
        tr("Cutting settings files") + " (*.xpar *.XPAR)");
    if (!new_filePath.isEmpty()) {
        QFileInfo fInfo(new_filePath);
        par.projDir = fInfo.dir().path();
        par.parFileName = fInfo.completeBaseName() + ".xpar";
        on_btnSave_clicked();
    }
}

void FormPassesStone::createButtons() {
    btnBack = new QPushButton(tr("Back"));
    btnBack->setStatusTip(tr("Return to Contour editor") + "   Alt+Left");
    btnBack->setShortcut(QKeySequence::Back);
    btnOpen = new QPushButton(tr("Open"));
    btnOpen->setStatusTip(tr("Open cutting settings from file") + "   Ctrl+O");
    btnOpen->setShortcut(QKeySequence("Ctrl+O"));
    btnSave = new QPushButton(tr("Save"));
    btnSave->setStatusTip(tr("Save cutting settings") + "   Ctrl+S");
    btnSave->setShortcut(QKeySequence("Ctrl+S"));
    btnSaveAs = new QPushButton(tr("Save as"));
    btnSaveAs->setStatusTip(tr("Save cutting settings into a new file"));
    btnDefault = new QPushButton(tr("Default"));
    btnDefault->setStatusTip(tr("Set default values"));
    btn5 = new QPushButton;
    btn6 = new QPushButton;
    btn7 = new QPushButton;
    btn8 = new QPushButton;
    btn9 = new QPushButton;
    btn10 = new QPushButton;
    btn11 = new QPushButton;
    btnGenerate = new QPushButton(tr("Generate"));
    btnGenerate->setStatusTip(tr("Generate G-code"));
    btnGenerate->setStyleSheet(QStringLiteral(
        "QPushButton { background: #e6a439; color: #263544; font-weight: bold; }"
        "QPushButton:pressed { background: #c88b28; }"
        "QPushButton:disabled { background: #d3d5d8; color: #7a7f84; }"));
    btnHelp = new QPushButton(tr("Help"));
    btnHelp->setStatusTip(tr("Open Help") + "   F1");
    btnHelp->setShortcut(QKeySequence::HelpContents);

    buttons = {btnBack, btnOpen, btnSave, btnSaveAs, btnDefault,
               btn5, btn6, btn7, btn8, btn9, btn10, btn11, btnGenerate, btnHelp};
    gridButtons = new QGridLayout;
    for (int i = 0; i < int(buttons.size()); ++i) {
        buttons[i]->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        gridButtons->addWidget(buttons[i], 0, i);
        gridButtons->setColumnStretch(i, 1);
        if (i >= 5 && i <= 11)
            buttons[i]->setEnabled(false);
    }

    connect(btnBack, &QPushButton::clicked, this, [this] { emit backPageClicked(); });
    connect(btnOpen, &QPushButton::clicked, this, &FormPassesStone::on_btnOpen_clicked);
    connect(btnSave, &QPushButton::clicked, this, &FormPassesStone::on_btnSave_clicked);
    connect(btnSaveAs, &QPushButton::clicked, this, &FormPassesStone::on_btnSaveAs_clicked);
    connect(btnDefault, &QPushButton::clicked, this, [this] {
        par.setDefaultCutParam();
        init();
    });
    connect(btnGenerate, &QPushButton::clicked, this, [this] {
        updateBacklashControls();
        par.cutParam.times = 1;
        emit generateClicked();
    });
    connect(btnHelp, &QPushButton::clicked, this, [this] { emit helpPageClicked(help_file); });
}

void FormPassesStone::setFontPointSize(int pointSize) {
    const auto setSize = [](QWidget* widget, int size) {
        QFont font = widget->font();
        font.setPointSize(size);
        widget->setFont(font);
    };
    for (QWidget* control : controls)
        setSize(control, pointSize);
    for (QPushButton* button : buttons)
        setSize(button, pointSize);
    setSize(labelTitle, pointSize + 6);
    setSize(inputSpeed, pointSize + 4);
    setSize(labelBacklashStatus, std::max(8, pointSize - 2));

    // Use font-relative dimensions rather than fixed pixel widths.
    const int height = QFontMetrics(inputWireOffset->font()).height();
    for (QDoubleSpinBox* spin : {inputWireOffset, inputAuxOffset,
                                inputWireBacklash, inputTab,
                                inputOvercut, inputSpeed}) {
        spin->setMinimumHeight(height * 2);
    }
    inputSegmentPause->setMinimumHeight(height * 2);
    inputSpeed->setMinimumHeight(QFontMetrics(inputSpeed->font()).height() * 2);
    gridPasses->setHorizontalSpacing(height);
}

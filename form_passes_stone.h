#ifndef FORM_PASSES_STONE_H
#define FORM_PASSES_STONE_H

#include <QWidget>
#include <QRadioButton>
#include <QGroupBox>
#include <QLabel>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <vector>
#include "program_param.h"

class FormPassesStone : public QWidget {
    Q_OBJECT

    // Keep false until both MCU and FPGA support wire backlash compensation.
    static constexpr bool BACKLASH_SUPPORTED = false;

    const QString help_file = "passes.html";
    ProgramParam& par;

    QLabel* labelTitle;
    QLabel *labelWireOffset, *labelAuxOffset, *labelWireBacklash;
    QLabel *labelTab, *labelOvercut, *labelSpeed, *labelBacklashStatus;

    QDoubleSpinBox *inputWireOffset, *inputAuxOffset, *inputWireBacklash;
    QDoubleSpinBox *inputTab, *inputOvercut, *inputSpeed;
    QSpinBox* inputSegmentPause;

    QRadioButton *radioLeftSide, *radioRightSide;
    QRadioButton *radioLeftAux, *radioRightAux;
    QRadioButton *radioTabNone, *radioTabLength, *radioTabLast;

    QCheckBox *checkOffset, *checkAuxOffset, *checkWireBacklash;
    QCheckBox *checkTabPause, *checkSegmentPause;

    QGroupBox *groupCompensation, *groupFinishing, *groupCutting;
    QGroupBox *groupOffset, *groupAuxOffset, *groupTab;

    QPushButton *btnBack, *btnOpen, *btnSave, *btnSaveAs, *btnDefault;
    QPushButton *btn5, *btn6, *btn7, *btn8, *btn9, *btn10, *btn11;
    QPushButton *btnGenerate, *btnHelp;

    QGridLayout *gridPasses, *gridButtons;
    QVBoxLayout* mainLayout;

    std::vector<QPushButton*> buttons;
    std::vector<QWidget*> controls;

    void createPasses();
    void createButtons();
    void updateBacklashControls();

    void on_btnOpen_clicked();
    void on_btnSave_clicked();
    void on_btnSaveAs_clicked();

public:
    FormPassesStone(ProgramParam& par, QWidget *parent = nullptr);
    ~FormPassesStone() override = default;

    void init(bool uv_ena = false);
    void setFontPointSize(int pointSize);

signals:
    void backPageClicked();
    void generateClicked();
    void helpPageClicked(const QString& file_name);
};

#endif // FORM_PASSES_STONE_H

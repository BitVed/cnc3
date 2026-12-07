#ifndef FORM_SETTINGS_H
#define FORM_SETTINGS_H

#include <QWidget>
#include "program_param.h"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QGridLayout;
class QGroupBox;
class QPushButton;
class QSpinBox;

class FormSettings : public QWidget {
    Q_OBJECT

public:
    explicit FormSettings(ProgramParam& par, QWidget *parent = nullptr);
    void reset();
    void setFontPointSize(int pointSize);

signals:
    void homePageClicked();
    void helpPageClicked(const QString& file_name);
    void showInfo(const QString& text);
    void showWarning(const QString& text);
    void showError(const QString& text);
    void fontChanged(int fontSize);

private:
    ProgramParam& par;
    QComboBox *comboLanguage, *comboInputLevel;
    QSpinBox *numInputLevel;
    QCheckBox *checkReverseMotorX, *checkReverseMotorY, *checkSwapMotorXY;
    QGroupBox *groupAcc;
    QDoubleSpinBox *fnumAcc, *fnumDec, *fnumStep;
    QComboBox *motorInterface;
    QCheckBox *checkReverseEncX, *checkReverseEncY;
    QGroupBox *groupEnc;
    QDoubleSpinBox *fnumScaleX, *fnumScaleY, *fnumScaleEncX, *fnumScaleEncY;
#ifndef STONE
    QCheckBox *checkReverseMotorU, *checkReverseMotorV, *checkSwapMotorUV;
    QDoubleSpinBox *fnumScaleU, *fnumScaleV;
    QGroupBox *groupFeedback;
    QSpinBox *numLowThld, *numHighThld, *numLowThld2, *numHighThld2;
    QSpinBox *numRbTimeout, *numRbAttempts;
    QDoubleSpinBox *fnumRbLength, *fnumRbSpeed, *fnumFbAcc, *fnumFbDec;
    QWidget *createFeedbackPage();
#endif
    QWidget *createMachinePage();
    QGridLayout *createButtons();
    void init();
    void loadMachineFields();
    void saveDirections();
    void readSettings();
    void writeSettings();
};

#endif

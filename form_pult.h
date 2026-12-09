#ifndef FORMPULT_H
#define FORMPULT_H

#include <QWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QGroupBox>
#include <QTimer>

#include "program_param.h"
#include "pult_widget.h"
#include "start_stop_elapsed_timer.h"

class FormPult : public QWidget {
    Q_OBJECT

    const QString help_file = "pult.html";
    const int POLLING_TIME = 1000 / 5; // ms
    const unsigned ADC_POLLING_TIME = 1000; // ms

    ProgramParam& par;
    PultWidget* pultWidget;
    QTimer m_cncPollTimer, m_adcPollTimer;

    bool m_cncReaderEna {false}, m_adcEnable {false}, m_running_reg {false};

    QLabel *labelWidth, *labelRatio, *labelCurrent, *labelWireSpeed;
    std::vector<QLabel*> labels;

    QSpinBox *numWidth, *numRatio, *numCurrent, *numWireSpeed;
    std::vector<QSpinBox*> nums;

    QGroupBox *groupWidth, *groupRatio, *groupCurrent, *groupWireSpeed;

    QPushButton *m_btnHome, *m_btnWireDrive, *m_btnPump, *m_btnWireBreak, *m_btnHighVolt, *m_btnWidthDec, *m_btnWidthInc, *m_btnRatioInc, *m_btnRatioDec,\
        *m_btnCurrentDec, *m_btnCurrentInc, *m_btnWireSpeedDec, *m_btnWireSpeedInc, *btnHelp;

#ifndef STONE
    QPushButton *m_btnLowHighVolt = nullptr;
#endif

    std::vector<QPushButton*> buttons;

    QGridLayout* gridButtons;
    QVBoxLayout* mainLayout;

    bool cutStateAbortReq = false;
    FeedRate::Mode feedRateMode;

#ifdef STONE
    bool m_stoneActive = false;
    bool m_stoneStartPending = false;
    bool m_stoneMoving = false;

    int32_t m_stoneTargetX = 0;
    int32_t m_stoneTargetY = 0;

    void onStoneFeedRateChanged();
    void updateStoneMotion(const CncContext& ctx);
#endif

    void addButtons();
    void createButtonLayout();

    void _init();

    void startCncReader();
    void stopCncReader();

    void startAdc();
    void stopAdc();

    void controlsEnable(bool ena, bool force = false);
    void initButtons();

    void blockSignals(bool value);

private slots:
    void on_btnHome_clicked();

    void on_btnMove_clicked(bool dir = false);
    void on_btnSet_clicked();

    void on_btnCancel_clicked();

    void readCutState();    
    void readAdc();

public:
//    explicit FormRun(QWidget *parent = nullptr);
    FormPult(ProgramParam& par, QWidget *parent = nullptr);
    ~FormPult();

    void setFontPointSize(int pointSize);
    void init();

signals:
    void homePageClicked();
    void helpPageClicked(const QString& file_name);
};

#endif // FORMPULT_H

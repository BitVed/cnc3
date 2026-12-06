#ifndef FORMHOME_H
#define FORMHOME_H

#include <vector>

#include <QWidget>
#include <QPushButton>
#include <QTreeWidget>

#include <QVBoxLayout>
#include <QGridLayout>
#include <QStackedWidget>

#include "program_param.h"
#include "slicing_widget.h"
#include "slots_widget.h"
#include "uv_sizing_widget.h"
#include "main.h"

class WelcomeWidget;

class FormHome : public QWidget {
    Q_OBJECT

    ProgramParam& par;

    QTreeWidget *treeApps;
    QStackedWidget* stackedWidget;

    WelcomeWidget* widgetWelcome;
    SlicingWidget* widgetSlicing;
    SlotsWidget* widgetComb;
#ifndef STONE
    UVSizingWidget* widgetUVSizing;
#endif

    QPushButton *btnHome, *btnContour, *btnGCode, *btnRun, *btnSettings, *btnRec, *btnPult, *btnCenter, *btn8, *btn9, *btnTest, *btnMinimize, *btnShutdown, *btnHelp;
    QGridLayout* gridButtons;
    std::vector<QPushButton*> buttons;

    const QString help_file = "home.html";

    void createButtons();

public:
    explicit FormHome(ProgramParam& par, QWidget *parent = nullptr);
    ~FormHome();

    void setFontPointSize(int pointSize);
    void moveToWelcomeWidget();

signals:
    void contourPageClicked();
    void editPageClicked(bool plot = false);
    void runPageClicked(bool backup = false);
    void testPageClicked();
    void settingsPageClicked();
    void pultPageClicked();
    void centerPageClicked();
    void helpPageClicked(const QString& file_name);
    void programMinimize();

public slots:
    void connectCnc(bool reset = true);
};

#endif // FORMHOME_H

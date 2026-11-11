#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QMap>

#include "ui/screens/BaseScreen.h"

class QStackedWidget;

class MainWindow: public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onChangeScreenRequested(ScreenType nextScreen);
    void onExitAppRequested();

private:
    void registerScreen(ScreenType type, BaseScreen* screen);

    QStackedWidget* stackedWidget;
    QMap<ScreenType, BaseScreen*> screens;
};

#endif  // MAIN_WINDOW_H

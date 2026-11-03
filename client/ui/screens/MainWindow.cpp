#include "ui/screens/MainWindow.h"

#include <QStackedWidget>

#include "ui/screens/lobby/LobbyScreen.h"
#include "ui/screens/menu/MainMenuScreen.h"
#include "ui/screens/settings/SettingsScreen.h"
MainWindow::MainWindow(QWidget* parent):
        QMainWindow(parent), stackedWidget(new QStackedWidget(this)) {
    setWindowTitle("Stardew Valley - Lobby");
    setFixedSize(1000, 800);

    // Asignar el QStackedWidget como el contenedor central de la ventana
    setCentralWidget(stackedWidget);

    // Instanciar y registrar las pantallas en el gestor
    registerScreen(ScreenType::MainMenu, new MainMenuScreen(this));
    registerScreen(ScreenType::Lobby, new LobbyScreen(this));
    registerScreen(ScreenType::Settings, new SettingsScreen(this));

    // Definir la pantalla inicial al abrir la aplicación
    onChangeScreenRequested(ScreenType::MainMenu);
}

void MainWindow::registerScreen(ScreenType type, BaseScreen* screen) {
    screens[type] = screen;
    stackedWidget->addWidget(screen);

    // Conectar las señales de BaseScreen con los slots del gestor
    connect(screen, &BaseScreen::requestScreenChange, this, &MainWindow::onChangeScreenRequested);
    connect(screen, &BaseScreen::requestExitApp, this, &MainWindow::onExitAppRequested);
}

void MainWindow::onChangeScreenRequested(ScreenType nextScreen) {
    if (!screens.contains(nextScreen)) {
        return;
    }

    // Hook al salir de la pantalla actual (p. ej. pausar música o limpiar timers)
    BaseScreen* current = qobject_cast<BaseScreen*>(stackedWidget->currentWidget());
    if (current) {
        current->onExit();
    }

    // Cambiar la vista visible en el QStackedWidget
    BaseScreen* target = screens[nextScreen];
    stackedWidget->setCurrentWidget(target);

    // Hook al entrar a la nueva pantalla (p. ej. recargar datos de la sala)
    target->onEnter();
}

void MainWindow::onExitAppRequested() { close(); }

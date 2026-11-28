#include <QApplication>
#include <QGuiApplication>
#include <QMessageBox>
#include <QScreen>
#include <QTimer>
#include <algorithm>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>

#include "client/audio/AudioManager.h"
#include "client/network/ServerConnection.h"
#include "common/config/config_loader.h"
#include "ui/screens/MainWindow.h"
#include "ui/utils/ClientSettings.h"
#include "ui/utils/UiTheme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setFont(UiTheme::font());

    GameConfig config;
    try {
        config = ConfigLoader::load("config/game.toml");
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Stardew Valley",
                              QString("No se pudo cargar config/game.toml: %1").arg(error.what()));
        return 1;
    }

    AudioManager audioManager(config.audio);
    audioManager.setMusicVolume(static_cast<uint8_t>(
            std::clamp(ClientSettings::musicVolume(config.audio.music_volume), 0, 100)));
    audioManager.setSoundVolume(static_cast<uint8_t>(
            std::clamp(ClientSettings::soundVolume(config.audio.sound_volume), 0, 100)));

    bool fullscreen = ClientSettings::fullscreen();

    MainWindow window(audioManager);
    // Los argumentos siguen funcionando: si vienen dados, conectan y entran directo al menú.
    if (argc == 3) {
        window.onConnectRequested(argv[1], argv[2]);
    }
    if (fullscreen) {
        QScreen* screen = QGuiApplication::primaryScreen();
        if (screen) {
            window.setGeometry(screen->geometry());
        }
        window.setWindowState(Qt::WindowFullScreen);
        window.show();
    } else {
        window.showMaximized();
    }
    window.raise();
    window.activateWindow();
    QTimer::singleShot(0, &window, [&window]() {
        window.raise();
        window.activateWindow();
        window.setFocus();
    });

    return app.exec();
}

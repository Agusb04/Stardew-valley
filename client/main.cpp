#include <QApplication>
#include <QGuiApplication>
#include <QMessageBox>
#include <QScreen>
#include <QSettings>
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

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <host> <port>\n";
        return 1;
    }

    QApplication app(argc, argv);

    GameConfig config;
    try {
        config = ConfigLoader::load("config/game.toml");
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Stardew Valley",
                              QString("No se pudo cargar config/game.toml: %1").arg(error.what()));
        return 1;
    }

    QSettings settings("StardewValley", "TP");
    AudioManager audioManager(config.audio);
    audioManager.setMusicVolume(static_cast<uint8_t>(
            std::clamp(settings.value("music_volume", config.audio.music_volume).toInt(), 0, 100)));
    audioManager.setSoundVolume(static_cast<uint8_t>(
            std::clamp(settings.value("sound_volume", config.audio.sound_volume).toInt(), 0, 100)));
    audioManager.playMusic(MusicTrack::STARTUP);

    std::unique_ptr<ServerConnection> connection;
    try {
        connection = std::make_unique<ServerConnection>(argv[1], argv[2]);
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Stardew Valley",
                              QString("No se pudo conectar al servidor: %1").arg(error.what()));
        return 1;
    }

    bool fullscreen = settings.value("fullscreen", true).toBool();

    MainWindow window(*connection, audioManager);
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

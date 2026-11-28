#ifndef GAMEPLAY_COMMAND_ROUTER_H
#define GAMEPLAY_COMMAND_ROUTER_H
#pragma once

#include <QObject>

class AudioManager;
class InGameScreen;
class ServerConnection;

// Traduce las señales de la partida en comandos de red y efectos de sonido. MainWindow
// conserva la navegación entre pantallas; acá solo vive el cableado jugable.
class GameplayCommandRouter: public QObject {
    Q_OBJECT

public:
    GameplayCommandRouter(AudioManager& audioManager, InGameScreen* screen,
                          QObject* parent = nullptr);

    void wire(ServerConnection* connection);

private:
    AudioManager& audioManager;
    InGameScreen* screen;
    ServerConnection* connection = nullptr;
};

#endif  // GAMEPLAY_COMMAND_ROUTER_H

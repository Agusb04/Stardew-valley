#ifndef LOBBY_RESPONSE_HANDLER_H
#define LOBBY_RESPONSE_HANDLER_H
#pragma once

#include <QObject>
#include <QString>
#include <cstdint>
#include <functional>
#include <optional>

#include "client/network/ServerMessage.h"
#include "common/constants/model/CharacterAppearance.h"

class AudioManager;
class InGameScreen;
class LobbyScreen;
class ResumeGameScreen;
class QWidget;

// Interpreta las respuestas del lobby: actualiza listas, decide la entrada a la partida
// y muestra los errores. MainWindow sigue siendo quien navega entre pantallas.
class LobbyResponseHandler: public QObject {
    Q_OBJECT

public:
    using EnterGame = std::function<void(const QString&, const QString&, const QString&,
                                         std::optional<uint16_t>)>;

    struct Context {
        LobbyScreen* lobbyScreen = nullptr;
        ResumeGameScreen* resumeScreen = nullptr;
        InGameScreen* inGameScreen = nullptr;
        AudioManager* audioManager = nullptr;
        QWidget* dialogParent = nullptr;
        QString* pendingInviteCode = nullptr;
        QString* pendingPlayerName = nullptr;
        CharacterAppearance* pendingAppearance = nullptr;
        bool* gameIsMultiplayer = nullptr;
        bool* gameIsOwner = nullptr;
        EnterGame enterGame;
    };

    explicit LobbyResponseHandler(Context context, QObject* parent = nullptr);

    void handle(const LobbyResponseMsg& response);

private:
    Context context_;
};

#endif  // LOBBY_RESPONSE_HANDLER_H

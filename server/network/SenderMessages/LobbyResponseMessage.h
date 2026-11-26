#ifndef LOBBY_RESPONSE_MESSAGE_H
#define LOBBY_RESPONSE_MESSAGE_H

#include <utility>

#include "OutGoingMessages.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "common/protocolo/ServerOperation.h"
#include "server/lobby/LobbyResponses.h"

class LobbyResponseMessage final: public OutGoingMessage {
private:
    LobbyOperation operation;
    LobbyCommandResponse response;

public:
    LobbyResponseMessage(LobbyOperation operation, LobbyCommandResponse response):
            operation(operation), response(std::move(response)) {}

    void send(ServerProtocol& protocol) const override {
        protocol.sendByte(static_cast<uint8_t>(ServerOperation::LOBBY_RESPONSE));
        protocol.sendByte(static_cast<uint8_t>(operation));

        if (!response.success) {
            protocol.sendError(response.code);
            return;
        }
        if (operation == LobbyOperation::CREATE_GAME && response.gameId.has_value()) {
            protocol.sendGameCreated(*response.gameId, response.inviteCode.value_or(""),
                                     response.sessionToken.value_or(""),
                                     response.maxPlayers.value_or(0),
                                     response.playerId.value_or(0));
            return;
        }
        if (operation == LobbyOperation::LIST_GAMES && response.games.has_value()) {
            protocol.sendGameList(*response.games);
            return;
        }
        if (operation == LobbyOperation::LIST_SAVED_GAMES && response.savedGames.has_value()) {
            protocol.sendSavedGameList(*response.savedGames);
            return;
        }
        if (operation == LobbyOperation::JOIN_GAME) {
            protocol.sendGameJoined(response.gameId.value_or(0), response.sessionToken.value_or(""),
                                    response.playerId.value_or(0));
            return;
        }
        protocol.sendOk();  // CONVERT_TO_MULTIPLAYER y QUIT_GAME: solo el resultado
    }
};

#endif

#ifndef LOBBY_RESPONSE_MESSAGE_H
#define LOBBY_RESPONSE_MESSAGE_H

#include <utility>

#include "OutGoingMessages.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "common/constants/lobby/LobbyResponses.h"
#include "server/protocol/ServerOperation.h"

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
        if (response.gameId.has_value()) {
            protocol.sendGameCreated(*response.gameId);
            return;
        }
        if (response.games.has_value()) {
            protocol.sendGameList(*response.games);
            return;
        }
        protocol.sendGameJoined();
    }
};

#endif

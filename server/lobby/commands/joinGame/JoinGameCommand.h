#ifndef JOIN_GAME_COMMAND_H
#define JOIN_GAME_COMMAND_H
#include <string>

#include "../LobbyCommand.h"
#include "common/constants/lobby/LobbyResponses.h"
#include "common/constants/model/CharacterAppearance.h"
class JoinGameCommand: public LobbyCommand {
protected:
    uint16_t clientId;
    std::string inviteCode;
    std::string playerName;
    std::string sessionToken;
    CharacterAppearance appearance;

public:
    JoinGameCommand(uint16_t clientId, const std::string& inviteCode, const std::string& playerName,
                    const std::string& sessionToken, const CharacterAppearance& appearance = {}):
            clientId(clientId),
            inviteCode(inviteCode),
            playerName(playerName),
            sessionToken(sessionToken),
            appearance(appearance) {}

    LobbyCommandResponse execute(Lobby& lobby) override;
};
#endif

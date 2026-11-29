#ifndef CREATE_GAME_COMMAND_H
#define CREATE_GAME_COMMAND_H

#include <cstdint>
#include <string>

#include "../LobbyCommand.h"
#include "common/constants/model/CharacterAppearance.h"

class CreateGameCommand: public LobbyCommand {
protected:
    uint16_t clientId;
    std::string gameName;
    std::string playerName;
    uint8_t maxPlayers;
    CharacterAppearance appearance;
    std::string mapId;
    bool cheatsEnabled;

public:
    CreateGameCommand(uint16_t clientId, const std::string& gameName, const std::string& playerName,
                      uint8_t maxPlayers, const CharacterAppearance& appearance = {},
                      const std::string& mapId = "default", bool cheatsEnabled = true):
            clientId(clientId),
            gameName(gameName),
            playerName(playerName),
            maxPlayers(maxPlayers),
            appearance(appearance),
            mapId(mapId),
            cheatsEnabled(cheatsEnabled) {}

    LobbyCommandResponse execute(Lobby& lobby) override;
};

#endif

#include "LobbyCommandFactory.h"

#include <memory>
#include <string>

#include "LobbyCommand.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "createGame/CreateGameCommand.h"
#include "joinGame/JoinGameCommand.h"
#include "listGames/ListGamesCommand.h"
LobbyCommandFactory::LobbyCommandFactory() {
    commands[LobbyOperation::JOIN_GAME] = &LobbyCommandFactory::createJoinGameCommand;
    commands[LobbyOperation::CREATE_GAME] = &LobbyCommandFactory::createCreateGameCommand;
    commands[LobbyOperation::LIST_GAMES] = &LobbyCommandFactory::createListGamesCommand;
}
std::unique_ptr<LobbyCommand> LobbyCommandFactory::createJoinGameCommand(uint16_t clientId,
                                                                         Protocol& protocol) {
    uint16_t gameId = protocol.receiveU16();
    uint16_t nameLength = protocol.receiveU16();
    std::string playerName = protocol.receiveString(nameLength);
    return std::make_unique<JoinGameCommand>(clientId, gameId, playerName);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createCreateGameCommand(uint16_t clientId,
                                                                           Protocol& protocol) {
    uint16_t gameNameLength = protocol.receiveU16();
    std::string gameName = protocol.receiveString(gameNameLength);
    uint16_t playerNameLength = protocol.receiveU16();
    std::string playerName = protocol.receiveString(playerNameLength);
    uint8_t maxPlayers = protocol.receiveByte();
    return std::make_unique<CreateGameCommand>(clientId, gameName, playerName, maxPlayers);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createListGamesCommand(uint16_t clientId,
                                                                          Protocol&) {
    return std::make_unique<ListGamesCommand>(clientId);
}

#include "LobbyCommandFactory.h"

#include "lobby/CreateGameCommand.h"
#include "lobby/JoinGameCommand.h"
#include "lobby/ListGamesCommand.h"

#include "LobbyCommand.h"
LobbyCommandFactory::LobbyCommandFactory() {
    commands[LobbyOperation::JOIN_GAME] = &LobbyCommandFactory::createJoinGameCommand;
    commands[LobbyOperation::CREATE_GAME] = &LobbyCommandFactory::createCreateGameCommand;
    commands[LobbyOperation::LIST_GAMES] = &LobbyCommandFactory::createListGamesCommand;
}
std::unique_ptr<LobbyCommand> LobbyCommandFactory::createJoinGameCommand(uint16_t clientId,
                                                                         Protocol& protocol) {
    uint16_t gameId = protocol.receive_u16();
    uint16_t nameLength = protocol.receive_u16();
    std::string playerName = protocol.receive_string(nameLength);
    return std::make_unique<JoinGameCommand>(clientId, gameId, playerName);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createCreateGameCommand(uint16_t clientId,
                                                                           Protocol& protocol) {
    uint16_t gameNameLength = protocol.receive_u16();
    std::string gameName = protocol.receive_string(gameNameLength);
    uint16_t playerNameLength = protocol.receive_u16();
    std::string playerName = protocol.receive_string(playerNameLength);
    uint8_t maxPlayers = protocol.receive_byte();
    return std::make_unique<CreateGameCommand>(clientId, gameName, playerName, maxPlayers);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createListGamesCommand(uint16_t clientId,
                                                                          Protocol& protocol) {
    return std::make_unique<ListGamesCommand>(clientId);
}
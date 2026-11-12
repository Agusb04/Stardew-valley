#include "LobbyCommandFactory.h"

#include <memory>
#include <string>

#include "LobbyCommand.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "common/constants/model/CharacterAppearance.h"
#include "convertToMultiplayer/ConvertToMultiplayerCommand.h"
#include "createGame/CreateGameCommand.h"
#include "joinGame/JoinGameCommand.h"
#include "listGames/ListGamesCommand.h"
#include "quitGame/QuitGameCommand.h"

namespace {
std::string receiveLengthPrefixed(Protocol& protocol) {
    const uint16_t length = protocol.receiveU16();
    return protocol.receiveString(length);
}

CharacterAppearance receiveAppearance(Protocol& protocol) {
    CharacterAppearance appearance;
    appearance.skinIndex = protocol.receiveByte();
    appearance.hairIndex = protocol.receiveByte();
    appearance.shirtIndex = protocol.receiveByte();
    appearance.pantsIndex = protocol.receiveByte();
    appearance.hatIndex = protocol.receiveByte();
    appearance.accessoryIndex = protocol.receiveByte();
    return appearance;
}
}  // namespace

LobbyCommandFactory::LobbyCommandFactory() {
    commands[LobbyOperation::JOIN_GAME] = &LobbyCommandFactory::createJoinGameCommand;
    commands[LobbyOperation::CREATE_GAME] = &LobbyCommandFactory::createCreateGameCommand;
    commands[LobbyOperation::LIST_GAMES] = &LobbyCommandFactory::createListGamesCommand;
    commands[LobbyOperation::CONVERT_TO_MULTIPLAYER] =
            &LobbyCommandFactory::createConvertToMultiplayerCommand;
    commands[LobbyOperation::QUIT_GAME] = &LobbyCommandFactory::createQuitGameCommand;
}
std::unique_ptr<LobbyCommand> LobbyCommandFactory::createJoinGameCommand(uint16_t clientId,
                                                                         Protocol& protocol) {
    const std::string inviteCode = receiveLengthPrefixed(protocol);
    const std::string playerName = receiveLengthPrefixed(protocol);
    const std::string sessionToken = receiveLengthPrefixed(protocol);
    const CharacterAppearance appearance = receiveAppearance(protocol);
    return std::make_unique<JoinGameCommand>(clientId, inviteCode, playerName, sessionToken,
                                             appearance);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createCreateGameCommand(uint16_t clientId,
                                                                           Protocol& protocol) {
    uint16_t gameNameLength = protocol.receiveU16();
    std::string gameName = protocol.receiveString(gameNameLength);
    uint16_t playerNameLength = protocol.receiveU16();
    std::string playerName = protocol.receiveString(playerNameLength);
    uint8_t maxPlayers = protocol.receiveByte();
    const CharacterAppearance appearance = receiveAppearance(protocol);
    const std::string mapId = receiveLengthPrefixed(protocol);
    return std::make_unique<CreateGameCommand>(clientId, gameName, playerName, maxPlayers,
                                               appearance, mapId);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createListGamesCommand(uint16_t clientId,
                                                                          Protocol&) {
    return std::make_unique<ListGamesCommand>(clientId);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createConvertToMultiplayerCommand(
        uint16_t clientId, Protocol&) {
    return std::make_unique<ConvertToMultiplayerCommand>(clientId);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createQuitGameCommand(uint16_t clientId,
                                                                         Protocol&) {
    return std::make_unique<QuitGameCommand>(clientId);
}

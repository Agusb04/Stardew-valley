#include "LobbyCommandFactory.h"

#include <memory>
#include <stdexcept>
#include <string>

#include "LobbyCommand.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "common/constants/lobby/ProtocolLimits.h"
#include "common/constants/model/CharacterAppearance.h"
#include "convertToMultiplayer/ConvertToMultiplayerCommand.h"
#include "createGame/CreateGameCommand.h"
#include "joinGame/JoinGameCommand.h"
#include "listGames/ListGamesCommand.h"
#include "listSavedGames/ListSavedGamesCommand.h"
#include "quitGame/QuitGameCommand.h"
#include "server/network/NetworkLimits.h"

namespace {
// UTF-8 bien formado: sin bytes sueltos, sin secuencias sobrelargas, sin sustitutos (U+D800 a
// U+DFFF) ni valores sobre U+10FFFF. Un nombre inválido no sobreviviría al guardado en TOML.
bool isValidUtf8(const std::string& text) {
    std::size_t i = 0;
    while (i < text.size()) {
        const auto lead = static_cast<unsigned char>(text[i]);
        std::size_t extra = 0;
        uint32_t codePoint = 0;
        uint32_t minimum = 0;
        if (lead < 0x80) {
            ++i;
            continue;
        } else if (lead >= 0xC2 && lead <= 0xDF) {
            extra = 1;
            codePoint = lead & 0x1F;
            minimum = 0x80;
        } else if (lead >= 0xE0 && lead <= 0xEF) {
            extra = 2;
            codePoint = lead & 0x0F;
            minimum = 0x800;
        } else if (lead >= 0xF0 && lead <= 0xF4) {
            extra = 3;
            codePoint = lead & 0x07;
            minimum = 0x10000;
        } else {
            return false;
        }
        if (i + extra >= text.size()) {  // la secuencia queda cortada
            return false;
        }
        for (std::size_t k = 1; k <= extra; ++k) {
            const auto continuation = static_cast<unsigned char>(text[i + k]);
            if ((continuation & 0xC0) != 0x80) {
                return false;
            }
            codePoint = (codePoint << 6) | (continuation & 0x3F);
        }
        if (codePoint < minimum || codePoint > 0x10FFFF ||
            (codePoint >= 0xD800 && codePoint <= 0xDFFF)) {
            return false;
        }
        i += extra + 1;
    }
    return true;
}

// Lee un string con prefijo de largo. Si el largo declarado supera `maxLength` o el contenido tiene
// caracteres de control o no es UTF-8 válido, lanza: el Receiver lo trata como violación de
// protocolo y cierra la conexión. El largo se valida antes de reservar memoria para el string.
std::string receiveBounded(Protocol& protocol, std::size_t maxLength) {
    const uint16_t length = protocol.receiveU16();
    if (length > maxLength) {
        throw std::length_error("Pedido de lobby con un string demasiado largo");
    }
    std::string text = protocol.receiveString(length);
    for (const char c: text) {
        const auto byte = static_cast<unsigned char>(c);
        if (byte < 0x20 || byte == 0x7F) {
            throw std::invalid_argument("Pedido de lobby con caracteres de control");
        }
    }
    if (!isValidUtf8(text)) {
        throw std::invalid_argument("Pedido de lobby con un string que no es UTF-8 válido");
    }
    return text;
}

CharacterAppearance receiveAppearance(Protocol& protocol) {
    CharacterAppearance appearance;
    appearance.skinIndex = protocol.receiveByte();
    appearance.hairIndex = protocol.receiveByte();
    appearance.hairColorIndex = protocol.receiveByte();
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
    commands[LobbyOperation::LIST_SAVED_GAMES] = &LobbyCommandFactory::createListSavedGamesCommand;
    commands[LobbyOperation::CONVERT_TO_MULTIPLAYER] =
            &LobbyCommandFactory::createConvertToMultiplayerCommand;
    commands[LobbyOperation::QUIT_GAME] = &LobbyCommandFactory::createQuitGameCommand;
}
std::unique_ptr<LobbyCommand> LobbyCommandFactory::createJoinGameCommand(uint16_t clientId,
                                                                         Protocol& protocol) {
    const std::string inviteCode = receiveBounded(protocol, ProtocolLimits::MAX_INVITE_CODE_LENGTH);
    const std::string playerName = receiveBounded(protocol, ProtocolLimits::MAX_PLAYER_NAME_LENGTH);
    const std::string sessionToken =
            receiveBounded(protocol, ProtocolLimits::MAX_SESSION_TOKEN_LENGTH);
    const CharacterAppearance appearance = receiveAppearance(protocol);
    return std::make_unique<JoinGameCommand>(clientId, inviteCode, playerName, sessionToken,
                                             appearance);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createCreateGameCommand(uint16_t clientId,
                                                                           Protocol& protocol) {
    const std::string gameName = receiveBounded(protocol, ProtocolLimits::MAX_GAME_NAME_LENGTH);
    const std::string playerName = receiveBounded(protocol, ProtocolLimits::MAX_PLAYER_NAME_LENGTH);
    uint8_t maxPlayers = protocol.receiveByte();
    const CharacterAppearance appearance = receiveAppearance(protocol);
    const std::string mapId = receiveBounded(protocol, ProtocolLimits::MAX_MAP_ID_LENGTH);
    const bool cheatsEnabled = protocol.receiveByte() != 0;
    return std::make_unique<CreateGameCommand>(clientId, gameName, playerName, maxPlayers,
                                               appearance, mapId, cheatsEnabled);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createListGamesCommand(uint16_t clientId,
                                                                          Protocol&) {
    return std::make_unique<ListGamesCommand>(clientId);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createListSavedGamesCommand(uint16_t clientId,
                                                                               Protocol&) {
    return std::make_unique<ListSavedGamesCommand>(clientId);
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createConvertToMultiplayerCommand(
        uint16_t clientId, Protocol& protocol) {
    return std::make_unique<ConvertToMultiplayerCommand>(clientId, protocol.receiveByte());
}

std::unique_ptr<LobbyCommand> LobbyCommandFactory::createQuitGameCommand(uint16_t clientId,
                                                                         Protocol&) {
    return std::make_unique<QuitGameCommand>(clientId);
}

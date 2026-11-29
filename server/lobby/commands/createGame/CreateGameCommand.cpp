#include "CreateGameCommand.h"


LobbyCommandResponse CreateGameCommand::execute(Lobby& lobby) {
    auto result = lobby.createGame(clientId, playerName, gameName, maxPlayers, appearance, mapId,
                                   cheatsEnabled);
    if (result.code != GameResultCode::OK) {
        const char* text = result.code == GameResultCode::INVALID_MAP ?
                                   LobbyTexts::INVALID_MAP :
                                   LobbyTexts::GAME_CREATION_FAILED;
        return LobbyCommandResponse{false,        result.code,  text,
                                    std::nullopt, std::nullopt, std::nullopt,
                                    std::nullopt, std::nullopt, std::nullopt};
    }
    return LobbyCommandResponse{
            true,         GameResultCode::OK, LobbyTexts::OK,      result.gameId,
            std::nullopt, result.inviteCode,  result.sessionToken, result.maxPlayers,
            clientId};
}

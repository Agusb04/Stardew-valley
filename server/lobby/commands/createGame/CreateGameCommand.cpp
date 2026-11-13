#include "CreateGameCommand.h"


LobbyCommandResponse CreateGameCommand::execute(Lobby& lobby) {
    auto result = lobby.createGame(clientId, playerName, gameName, maxPlayers, appearance, mapId);
    if (result.code != GameResultCode::OK) {
        return LobbyCommandResponse{false,        result.code,  LobbyTexts::GAME_CREATION_FAILED,
                                    std::nullopt, std::nullopt, std::nullopt,
                                    std::nullopt, std::nullopt, std::nullopt};
    }
    return LobbyCommandResponse{
            true,         GameResultCode::OK, LobbyTexts::OK,      result.gameId,
            std::nullopt, result.inviteCode,  result.sessionToken, result.maxPlayers,
            clientId};
}

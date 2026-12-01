#include "CreateGameCommand.h"


LobbyCommandResponse CreateGameCommand::execute(Lobby& lobby) {
    auto result = lobby.createGame(clientId, playerName, gameName, maxPlayers, appearance, mapId,
                                   cheatsEnabled);
    if (result.code != GameResultCode::OK) {
        return LobbyCommandResponse{false,        result.code,  std::nullopt, std::nullopt,
                                    std::nullopt, std::nullopt, std::nullopt, std::nullopt};
    }
    return LobbyCommandResponse{true,
                                GameResultCode::OK,
                                result.gameId,
                                result.inviteCode,
                                result.sessionToken,
                                result.maxPlayers,
                                clientId};
}

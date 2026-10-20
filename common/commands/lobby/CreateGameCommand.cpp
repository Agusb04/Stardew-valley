#include "CreateGameCommand.h"

#include "server/lobby/Lobby.h"
LobbyCommandResponse CreateGameCommand::execute(Lobby& lobby) {
    auto result = lobby.createGame(clientId, playerName, gameName, maxPlayers);
    if (result.code != ErrorCode::OK) {
        return LobbyCommandResponse{false, result.code, ErrorMessages::GAME_CREATION_FAILED,
                                    std::nullopt, std::nullopt};
    }
    return LobbyCommandResponse{true, ErrorCode::OK, ErrorMessages::OK, result.gameId,
                                std::nullopt};
}

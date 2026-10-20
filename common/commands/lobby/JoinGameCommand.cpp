#include "JoinGameCommand.h"

#include "server/lobby/Lobby.h"
LobbyCommandResponse JoinGameCommand::execute(Lobby& lobby) {
    ErrorCode result = lobby.joinGame(gameId, clientId, playerName);
    if (result != ErrorCode::OK) {
        return LobbyCommandResponse{false, result, ErrorMessages::GAME_NOT_FOUND, std::nullopt,
                                    std::nullopt};
    }
    return LobbyCommandResponse{true, ErrorCode::OK, ErrorMessages::OK, std::nullopt, std::nullopt};
}

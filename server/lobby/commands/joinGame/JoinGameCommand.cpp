#include "JoinGameCommand.h"

LobbyCommandResponse JoinGameCommand::execute(Lobby& lobby) {
    GameResultCode result = lobby.joinGame(gameId, clientId, playerName);
    if (result != GameResultCode::OK) {
        return LobbyCommandResponse{false, result, LobbyTexts::GAME_NOT_FOUND, std::nullopt,
                                    std::nullopt};
    }
    return LobbyCommandResponse{true, GameResultCode::OK, LobbyTexts::OK, std::nullopt,
                                std::nullopt};
}

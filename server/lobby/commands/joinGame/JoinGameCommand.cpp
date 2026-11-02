#include "JoinGameCommand.h"

namespace {

const char* messageFor(GameResultCode code) {
    switch (code) {
        case GameResultCode::GAME_FULL:
            return LobbyTexts::GAME_FULL;
        case GameResultCode::PLAYER_NOT_FOUND:
            return LobbyTexts::PLAYER_NOT_FOUND;
        case GameResultCode::INVALID_OPERATION:
            return LobbyTexts::INVALID_OPERATION;
        case GameResultCode::GAME_CREATION_FAILED:
            return LobbyTexts::GAME_CREATION_FAILED;
        case GameResultCode::GAME_NOT_FOUND:
        case GameResultCode::OK:
            return LobbyTexts::GAME_NOT_FOUND;
    }
    return LobbyTexts::GAME_NOT_FOUND;
}

}  // namespace

LobbyCommandResponse JoinGameCommand::execute(Lobby& lobby) {
    GameResultCode result = lobby.joinGame(gameId, clientId, playerName);
    if (result != GameResultCode::OK) {
        return LobbyCommandResponse{false, result, messageFor(result), std::nullopt, std::nullopt};
    }
    return LobbyCommandResponse{true, GameResultCode::OK, LobbyTexts::OK, std::nullopt,
                                std::nullopt};
}

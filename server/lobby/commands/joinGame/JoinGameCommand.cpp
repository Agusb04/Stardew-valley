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
        case GameResultCode::INVALID_SESSION:
            return LobbyTexts::INVALID_SESSION;
        case GameResultCode::INVALID_INVITE_CODE:
            return LobbyTexts::INVALID_INVITE_CODE;
        case GameResultCode::INVALID_MAP:
            return LobbyTexts::INVALID_MAP;
        case GameResultCode::GAME_NOT_FOUND:
        case GameResultCode::OK:
            return LobbyTexts::GAME_NOT_FOUND;
    }
    return LobbyTexts::GAME_NOT_FOUND;
}

}  // namespace

LobbyCommandResponse JoinGameCommand::execute(Lobby& lobby) {
    const JoinGameResult result =
            lobby.joinGame(inviteCode, clientId, playerName, sessionToken, appearance);
    if (result.code != GameResultCode::OK) {
        return LobbyCommandResponse{false,        result.code,  messageFor(result.code),
                                    std::nullopt, std::nullopt, std::nullopt,
                                    std::nullopt, std::nullopt};
    }
    return LobbyCommandResponse{
            true,         GameResultCode::OK,  LobbyTexts::OK, result.gameId, std::nullopt,
            std::nullopt, result.sessionToken, std::nullopt,   clientId};
}

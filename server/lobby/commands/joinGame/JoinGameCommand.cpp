#include "JoinGameCommand.h"

LobbyCommandResponse JoinGameCommand::execute(Lobby& lobby) {
    const JoinGameResult result =
            lobby.joinGame(inviteCode, clientId, playerName, sessionToken, appearance);
    if (result.code != GameResultCode::OK) {
        return LobbyCommandResponse{false,        result.code,  std::nullopt, std::nullopt,
                                    std::nullopt, std::nullopt, std::nullopt};
    }
    return LobbyCommandResponse{true,         GameResultCode::OK,  result.gameId,
                                std::nullopt, result.sessionToken, std::nullopt,
                                clientId};
}

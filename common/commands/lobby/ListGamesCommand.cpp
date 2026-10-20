#include "ListGamesCommand.h"

#include <vector>

#include "server/lobby/Lobby.h"
LobbyCommandResponse ListGamesCommand::execute(Lobby& lobby) {
    auto games = lobby.getListGames();
    return LobbyCommandResponse{true, ErrorCode::OK, ErrorMessages::OK, std::nullopt, games};
}

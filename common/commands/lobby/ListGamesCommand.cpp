#include "ListGamesCommand.h"

#include <vector>

#include "../../constants/lobby/LobbyTexts.h"
#include "server/lobby/Lobby.h"

LobbyCommandResponse ListGamesCommand::execute(Lobby& lobby) {
    auto games = lobby.getListGames();
    return LobbyCommandResponse{true, GameResultCode::OK, LobbyTexts::OK, std::nullopt, games};
}

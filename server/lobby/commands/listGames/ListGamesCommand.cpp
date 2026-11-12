#include "ListGamesCommand.h"

#include <vector>

LobbyCommandResponse ListGamesCommand::execute(Lobby& lobby) {
    auto games = lobby.getListGames();
    return LobbyCommandResponse{true,  GameResultCode::OK, LobbyTexts::OK, std::nullopt,
                                games, std::nullopt,       std::nullopt};
}

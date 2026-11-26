#include "ListSavedGamesCommand.h"

#include "common/constants/lobby/LobbyTexts.h"

LobbyCommandResponse ListSavedGamesCommand::execute(Lobby& lobby) {
    return LobbyCommandResponse{true,         GameResultCode::OK,   LobbyTexts::OK, std::nullopt,
                                std::nullopt, std::nullopt,         std::nullopt,   std::nullopt,
                                std::nullopt, lobby.getSavedGames()};
}

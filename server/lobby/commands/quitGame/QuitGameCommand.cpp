#include "QuitGameCommand.h"

LobbyCommandResponse QuitGameCommand::execute(Lobby& lobby) {
    const GameResultCode result = lobby.quitGame(clientId);
    if (result != GameResultCode::OK) {
        return LobbyCommandResponse{false,        result,       std::nullopt,
                                    std::nullopt, std::nullopt, std::nullopt};
    }
    return LobbyCommandResponse{true,         GameResultCode::OK, std::nullopt,
                                std::nullopt, std::nullopt,       std::nullopt};
}

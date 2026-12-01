#include "ConvertToMultiplayerCommand.h"

LobbyCommandResponse ConvertToMultiplayerCommand::execute(Lobby& lobby) {
    const GameResultCode result = lobby.convertToMultiplayer(clientId, maxPlayers);
    if (result != GameResultCode::OK) {
        return LobbyCommandResponse{false,        result,       std::nullopt,
                                    std::nullopt, std::nullopt, std::nullopt};
    }
    return LobbyCommandResponse{true,         GameResultCode::OK, std::nullopt,
                                std::nullopt, std::nullopt,       std::nullopt};
}

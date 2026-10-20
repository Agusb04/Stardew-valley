#include "Lobby.h"

CreateGameResult Lobby::createGame(uint16_t playerId, const std::string& playerName,
                                   const std::string& gameName, uint8_t maxPlayers) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    uint16_t id = nextId++;

    games.emplace(id, GameWorld());

    gamesInfo[id] = GameInfo{.id = id,
                             .gameName = gameName,
                             .ownerName = playerName,
                             .isMultiplayer = false,
                             .maxPlayers = maxPlayers,
                             .currentPlayers = 1};

    // coordinar firma de addPlayer con Marto
    // if (!games[id].addPlayer(playerId, playerName)) {
    //     games.erase(id);
    //     gamesInfo.erase(id);
    //     return ErrorCode::GAME_CREATION_FAILED;
    // }
    return CreateGameResult{ErrorCode::OK, id};
}

ErrorCode Lobby::joinGame(uint16_t gameId, uint16_t playerId, const std::string& playerName) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto it = games.find(gameId);
    if (it == games.end())
        return ErrorCode::GAME_NOT_FOUND;

    GameInfo& info = gamesInfo[gameId];
    if (info.currentPlayers >= info.maxPlayers)
        return ErrorCode::GAME_FULL;

    info.currentPlayers++;
    info.isMultiplayer = (info.currentPlayers > 1);
    // it->second.addPlayer(playerId, playerName); Corregir metodo addPlayer del lado de GameWorld
    // para que solo reciba id y name por parametro.

    return ErrorCode::OK;
}
std::vector<GameInfo> Lobby::getListGames() const {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    std::vector<GameInfo> list;
    for (auto& [id, info]: gamesInfo) {
        list.push_back(info);
    }
    return list;
}

GameWorld* Lobby::getGame(uint16_t gameId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto it = games.find(gameId);
    if (it == games.end())
        return nullptr;
    return &it->second;
}
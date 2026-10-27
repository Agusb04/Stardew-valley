#include "Lobby.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

Lobby::Lobby(const GameConfig& config): config(config) {}

CreateGameResult Lobby::createGame(uint16_t playerId, const std::string& playerName,
                                   const std::string& gameName, uint8_t maxPlayers) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    uint16_t id = nextId++;

    GameWorld newGame(config);
    if (!newGame.addPlayer(playerId, playerName)) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, id};
    }

    games.try_emplace(id, std::move(newGame));
    playerGames[playerId] = id;

    gamesInfo[id] = GameInfo{.id = id,
                             .gameName = gameName,
                             .ownerName = playerName,
                             .isMultiplayer = false,
                             .maxPlayers = maxPlayers,
                             .currentPlayers = 1};

    return CreateGameResult{GameResultCode::OK, id};
}

GameResultCode Lobby::joinGame(uint16_t gameId, uint16_t playerId, const std::string& playerName) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto it = games.find(gameId);
    if (it == games.end()) {
        return GameResultCode::GAME_NOT_FOUND;
    }

    GameInfo& info = gamesInfo[gameId];
    if (info.currentPlayers >= info.maxPlayers) {
        return GameResultCode::GAME_FULL;
    }

    if (!it->second.addPlayer(playerId, playerName)) {
        return GameResultCode::INVALID_OPERATION;
    }

    info.currentPlayers++;
    info.isMultiplayer = (info.currentPlayers > 1);
    playerGames[playerId] = gameId;

    return GameResultCode::OK;
}
std::vector<GameInfo> Lobby::getListGames() const {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    std::vector<GameInfo> list;
    list.reserve(gamesInfo.size());

    std::transform(gamesInfo.begin(), gamesInfo.end(), std::back_inserter(list),
                   [](const auto& entry) { return entry.second; });

    return list;
}
std::vector<GameInfo> Lobby::getListGames() const {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    std::vector<GameInfo> list;
    list.reserve(gamesInfo.size());

    std::transform(gamesInfo.begin(), gamesInfo.end(), std::back_inserter(list),
                   [](const auto& entry) { return entry.second; });

    return list;
}

bool Lobby::executeGameCommand(uint16_t playerId, GameCommand& command) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    const auto playerGameIt = playerGames.find(playerId);
    if (playerGameIt == playerGames.end()) {
        return false;
    }

    const auto gameIt = games.find(playerGameIt->second);
    if (gameIt == games.end()) {
        return false;
    }

    command.execute(gameIt->second);
    return true;
}

void Lobby::updateTick(float deltaTime) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    for (auto& entry: games) {
        entry.second.updateTick(deltaTime);
    }
}

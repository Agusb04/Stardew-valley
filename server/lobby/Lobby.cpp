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

    if (playerGames.find(playerId) != playerGames.end()) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, 0};
    }

    const uint16_t id = nextId++;

    GameInfo info;
    info.id = id;
    info.gameName = gameName;
    info.ownerName = playerName;
    info.maxPlayers = maxPlayers;

    GameWorld newGame(config, GameMode::SINGLE_PLAYER, info);
    if (!newGame.addPlayer(playerId, playerName)) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, id};
    }

    games.try_emplace(id, std::move(newGame));
    playerGames[playerId] = id;

    return CreateGameResult{GameResultCode::OK, id};
}

GameResultCode Lobby::joinGame(uint16_t gameId, uint16_t playerId, const std::string& playerName) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    if (playerGames.find(playerId) != playerGames.end()) {
        return GameResultCode::INVALID_OPERATION;
    }

    auto it = games.find(gameId);
    if (it == games.end()) {
        return GameResultCode::GAME_NOT_FOUND;
    }

    GameWorld& game = it->second;
    if (game.getState() == GameState::FINISHED) {
        return GameResultCode::INVALID_OPERATION;
    }

    const auto existingPlayer = game.findPlayerByName(playerName);
    if (existingPlayer.has_value()) {
        if (game.isPlayerConnected(*existingPlayer)) {
            return GameResultCode::INVALID_OPERATION;
        }
        if (!game.reconnectPlayer(*existingPlayer, playerId)) {
            return GameResultCode::INVALID_OPERATION;
        }
    } else {
        if (game.getState() == GameState::PAUSED) {
            return GameResultCode::INVALID_OPERATION;
        }
        if (!game.addPlayer(playerId, playerName)) {
            return GameResultCode::GAME_FULL;
        }
    }

    playerGames[playerId] = gameId;

    if (game.getConnectedPlayerCount() > 1) {
        game.setMode(GameMode::MULTIPLAYER);
    }
    if (game.getState() == GameState::PAUSED) {
        game.activate();
    }

    return GameResultCode::OK;
}

std::vector<GameInfo> Lobby::getListGames() const {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    std::vector<GameInfo> list;
    list.reserve(games.size());

    for (const auto& [id, game]: games) {
        list.push_back(game.toGameInfo());
    }

    return list;
}

std::vector<std::pair<uint16_t, Snapshot>> Lobby::makeSnapshots() const {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    std::vector<std::pair<uint16_t, Snapshot>> snapshots;
    for (const auto& gameEntry: games) {
        const GameWorld& game = gameEntry.second;
        for (const auto& playerEntry: game.getPlayers()) {
            const uint16_t playerId = playerEntry.first;
            if (game.isPlayerConnected(playerId)) {
                snapshots.emplace_back(playerId, game.makeSnapshot(playerId, false));
            }
        }
    }
    return snapshots;
}

GameWorld* Lobby::getGame(uint16_t gameId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto it = games.find(gameId);
    if (it == games.end()) {
        return nullptr;
    }
    return &it->second;
}

bool Lobby::executeGameCommand(uint16_t clientId, GameCommand& command) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto playerIt = playerGames.find(clientId);
    if (playerIt == playerGames.end()) {
        return false;
    }

    auto gameIt = games.find(playerIt->second);
    if (gameIt == games.end()) {
        return false;
    }

    return gameIt->second.executeGameCommand(clientId, command);
}

void Lobby::updateTick(float deltaTime) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    for (auto& [id, game]: games) {
        if (game.getState() == GameState::ACTIVE) {
            game.updateTick(deltaTime);
        }
    }
}

void Lobby::onPlayerDisconnected(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto playerIt = playerGames.find(clientId);
    if (playerIt == playerGames.end()) {
        return;
    }

    const uint16_t gameId = playerIt->second;
    playerGames.erase(playerIt);

    auto gameIt = games.find(gameId);
    if (gameIt == games.end()) {
        return;
    }

    GameWorld& game = gameIt->second;
    game.disconnectPlayer(clientId);

    if (game.getState() == GameState::ACTIVE && !game.hasConnectedPlayers()) {
        game.pause();
        game.setLastSnapshot(game.makeSnapshot());
    }
}

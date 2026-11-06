#include "server/gameLoop.h"

#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "server/network/SenderMessages/NotificationMessage.h"
#include "server/network/SenderMessages/SnapshotMessage.h"

namespace {
constexpr auto TICK_DURATION = std::chrono::milliseconds(16);
}

GameLoop::GameLoop(const GameConfig& config, const GameInfo& info):
        gameWorld(config, GameMode::SINGLE_PLAYER, info) {}

GameLoop::~GameLoop() {
    stop();
    join();
}

void GameLoop::addSender(uint16_t clientId, std::shared_ptr<OutgoingQueue> sender) {
    std::lock_guard<std::mutex> lock(loopMtx);
    if (sender) {
        senders[clientId] = std::move(sender);
    }
}

void GameLoop::removeSender(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(loopMtx);
    senders.erase(clientId);
}

void GameLoop::pushCommand(std::unique_ptr<GameCommand> command) {
    commandQueue.push(std::move(command));
}

bool GameLoop::processPendingCommands() {
    std::unique_ptr<GameCommand> command;

    try {
        while (commandQueue.try_pop(command)) {
            if (command) {
                std::lock_guard<std::mutex> lock(loopMtx);
                gameWorld.executeGameCommand(command->getClientId(), *command);
            }
        }
    } catch (const ClosedQueue&) {
        return false;
    }

    return true;
}

void GameLoop::updateTick(float deltaTime) {
    std::lock_guard<std::mutex> lock(loopMtx);
    if (gameWorld.getState() == GameState::ACTIVE) {
        gameWorld.updateTick(deltaTime);
    }
}

void GameLoop::sendSnapshots() {
    std::lock_guard<std::mutex> lock(loopMtx);
    for (const auto& playerEntry: gameWorld.getPlayers()) {
        const uint16_t playerId = playerEntry.first;
        if (gameWorld.isPlayerConnected(playerId)) {
            auto it = senders.find(playerId);
            if (it != senders.end() && it->second) {
                try {
                    it->second->try_push(std::make_unique<SnapshotMessage>(
                            gameWorld.makeSnapshot(playerId, false)));
                } catch (const ClosedQueue&) {
                    // Ignora si la cola saliente esta cerrada
                }
            }
        }
    }
}

void GameLoop::sendNotifications() {
    std::lock_guard<std::mutex> lock(loopMtx);
    const std::vector<Notification> notifications = gameWorld.takeNotifications();
    if (notifications.empty()) {
        return;
    }

    for (const auto& playerEntry: gameWorld.getPlayers()) {
        const uint16_t playerId = playerEntry.first;
        if (!gameWorld.isPlayerConnected(playerId)) {
            continue;
        }

        auto it = senders.find(playerId);
        if (it != senders.end() && it->second) {
            try {
                it->second->try_push(std::make_unique<NotificationMessage>(notifications));
            } catch (const ClosedQueue&) {
                // Ignora si la cola saliente esta cerrada
            }
        }
    }
}

std::vector<std::pair<uint16_t, Snapshot>> GameLoop::makeSnapshots() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    std::vector<std::pair<uint16_t, Snapshot>> snapshots;
    for (const auto& playerEntry: gameWorld.getPlayers()) {
        const uint16_t playerId = playerEntry.first;
        if (gameWorld.isPlayerConnected(playerId)) {
            snapshots.emplace_back(playerId, gameWorld.makeSnapshot(playerId, false));
        }
    }
    return snapshots;
}

bool GameLoop::addPlayer(uint16_t playerId, const std::string& playerName,
                         std::shared_ptr<OutgoingQueue> sender) {
    std::lock_guard<std::mutex> lock(loopMtx);
    if (!gameWorld.addPlayer(playerId, playerName)) {
        return false;
    }
    if (sender) {
        senders[playerId] = std::move(sender);
    }
    return true;
}

GameResultCode GameLoop::joinPlayer(uint16_t playerId, const std::string& playerName,
                                    std::shared_ptr<OutgoingQueue> sender) {
    std::lock_guard<std::mutex> lock(loopMtx);

    if (gameWorld.getState() == GameState::FINISHED) {
        return GameResultCode::INVALID_OPERATION;
    }

    const auto existingPlayer = gameWorld.findPlayerByName(playerName);
    if (existingPlayer.has_value()) {
        if (gameWorld.isPlayerConnected(*existingPlayer)) {
            return GameResultCode::INVALID_OPERATION;
        }
        if (!gameWorld.reconnectPlayer(*existingPlayer, playerId)) {
            return GameResultCode::INVALID_OPERATION;
        }
    } else {
        if (gameWorld.getState() == GameState::PAUSED) {
            return GameResultCode::INVALID_OPERATION;
        }
        if (!gameWorld.addPlayer(playerId, playerName)) {
            return GameResultCode::GAME_FULL;
        }
    }

    if (sender) {
        senders[playerId] = std::move(sender);
    }

    if (gameWorld.getConnectedPlayerCount() > 1) {
        gameWorld.setMode(GameMode::MULTIPLAYER);
    }
    if (gameWorld.getState() == GameState::PAUSED) {
        gameWorld.activate();
    }

    return GameResultCode::OK;
}

void GameLoop::onPlayerDisconnected(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(loopMtx);
    senders.erase(clientId);
    gameWorld.disconnectPlayer(clientId);

    if (gameWorld.getState() == GameState::ACTIVE && !gameWorld.hasConnectedPlayers()) {
        gameWorld.pause();
        gameWorld.setLastSnapshot(gameWorld.makeSnapshot());
    }
}

bool GameLoop::executeGameCommand(uint16_t clientId, GameCommand& command) {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.executeGameCommand(clientId, command);
}

GameInfo GameLoop::toGameInfo() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.toGameInfo();
}

uint8_t GameLoop::getConnectedPlayerCount() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return static_cast<uint8_t>(gameWorld.getConnectedPlayerCount());
}

uint8_t GameLoop::getMaxPlayers() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.getGameInfo().maxPlayers;
}

GameState GameLoop::getState() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.getState();
}

GameMode GameLoop::getMode() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.getMode();
}

bool GameLoop::isPlayerConnected(uint16_t id) const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.isPlayerConnected(id);
}

bool GameLoop::hasConnectedPlayers() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.hasConnectedPlayers();
}

uint32_t GameLoop::getCurrentDay() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.getCurrentDay();
}

Player* GameLoop::getPlayer(uint16_t id) {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.getPlayer(id);
}

const Player* GameLoop::getPlayer(uint16_t id) const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.getPlayer(id);
}

void GameLoop::finish() {
    std::lock_guard<std::mutex> lock(loopMtx);
    gameWorld.finish();
}

const std::optional<Snapshot>& GameLoop::getLastSnapshot() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.getLastSnapshot();
}

GameWorld& GameLoop::getGameWorld() { return gameWorld; }

const GameWorld& GameLoop::getGameWorld() const { return gameWorld; }

void GameLoop::stop() {
    if (stopped.exchange(true)) {
        return;
    }
    Thread::stop();
    try {
        commandQueue.close();
    } catch (...) {}
}

void GameLoop::run() {
    auto previousTick = std::chrono::steady_clock::now();

    while (should_keep_running()) {
        const auto tickStart = std::chrono::steady_clock::now();
        const std::chrono::duration<float> elapsed = tickStart - previousTick;
        previousTick = tickStart;

        if (!processPendingCommands()) {
            break;
        }

        updateTick(elapsed.count());
        sendSnapshots();
        sendNotifications();

        std::this_thread::sleep_until(tickStart + TICK_DURATION);
    }
}

#include "server/gameLoop.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <iterator>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "server/contracts/persistence/ISaveStore.h"
#include "server/contracts/persistence/SaveData.h"
#include "server/network/NetworkLimits.h"
#include "server/network/SenderMessages/ChatMessage.h"
#include "server/network/SenderMessages/DayEndMessages.h"
#include "server/network/SenderMessages/GiftOfferMessage.h"
#include "server/network/SenderMessages/GiftResultMessage.h"
#include "server/network/SenderMessages/NotificationMessage.h"
#include "server/network/SenderMessages/SnapshotMessage.h"

namespace {
constexpr auto TICK_DURATION = std::chrono::milliseconds(5);
constexpr float MAX_TICK_DELTA_SECONDS = 0.25f;
constexpr std::size_t MAX_COMMANDS_PER_TICK = 256;
constexpr std::size_t SESSION_TOKEN_BYTES = 16;

// Token aleatorio no adivinable (hex) para identificar a un jugador al reconectarse.
std::string generateSessionToken() {
    static constexpr char HEX[] = "0123456789abcdef";
    std::random_device entropy;
    std::string token;
    token.reserve(SESSION_TOKEN_BYTES * 2);
    for (std::size_t i = 0; i < SESSION_TOKEN_BYTES; ++i) {
        const auto byte = static_cast<uint8_t>(entropy());
        token.push_back(HEX[byte >> 4]);
        token.push_back(HEX[byte & 0x0F]);
    }
    return token;
}
}  // namespace

GameLoop::GameLoop(const GameConfig& config, const GameInfo& info,
                   std::shared_ptr<const WorldMap> world):
        gameWorld(config, GameMode::SINGLE_PLAYER, info, std::move(world)),
        commandQueue(static_cast<unsigned int>(NetworkLimits::MAX_PENDING_COMMANDS)),
        outbound(gameWorld, loopMtx, senders, lastDayEndState) {}

GameLoop::~GameLoop() { stopAndJoin(); }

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

bool GameLoop::pushCommand(std::unique_ptr<GameCommand> command) {
    return commandQueue.try_push(std::move(command));
}

bool GameLoop::processPendingCommands() {
    std::unique_ptr<GameCommand> command;

    try {
        for (std::size_t processed = 0; processed < MAX_COMMANDS_PER_TICK; ++processed) {
            if (!commandQueue.try_pop(command)) {
                break;
            }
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
    std::unique_lock<std::mutex> lock(loopMtx);
    const GameState state = gameWorld.getState();
    if (state == GameState::ACTIVE || state == GameState::DAY_ENDING) {
        gameWorld.updateTick(deltaTime);
    }
    if (saveRequested_.exchange(false)) {
        writeSaveLocked(lock);
    }
}

void GameLoop::sendDayEndMessages() { outbound.sendDayEndMessages(); }
void GameLoop::sendSnapshots() { outbound.sendSnapshots(); }
void GameLoop::sendNotifications() { outbound.sendNotifications(); }
void GameLoop::sendChatMessages() { outbound.sendChatMessages(); }
void GameLoop::sendGiftMessages() { outbound.sendGiftMessages(); }
std::vector<std::pair<uint16_t, Snapshot>> GameLoop::makeSnapshots() const {
    return outbound.makeSnapshots();
}

bool GameLoop::addPlayer(uint16_t playerId, const std::string& playerName,
                         std::shared_ptr<OutgoingQueue> sender,
                         const CharacterAppearance& appearance) {
    std::lock_guard<std::mutex> lock(loopMtx);
    if (!gameWorld.addPlayer(playerId, playerName, appearance)) {
        return false;
    }
    sessionTokens[playerName] = generateSessionToken();
    if (sender) {
        senders[playerId] = std::move(sender);
    }
    return true;
}

std::string GameLoop::getSessionToken(const std::string& playerName) const {
    std::lock_guard<std::mutex> lock(loopMtx);
    const auto it = sessionTokens.find(playerName);
    return it == sessionTokens.end() ? std::string() : it->second;
}

GameResultCode GameLoop::joinPlayer(uint16_t playerId, const std::string& playerName,
                                    const std::string& sessionToken,
                                    std::shared_ptr<OutgoingQueue> sender,
                                    const CharacterAppearance& appearance) {
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMtx);
    std::lock_guard<std::mutex> lock(loopMtx);

    if (gameWorld.getState() == GameState::FINISHED) {
        return GameResultCode::INVALID_OPERATION;
    }

    const auto existingPlayer = gameWorld.findPlayerByName(playerName);
    if (existingPlayer.has_value()) {
        if (gameWorld.isPlayerConnected(*existingPlayer)) {
            return GameResultCode::INVALID_OPERATION;
        }
        const uint8_t capacity = gameWorld.getGameInfo().maxPlayers;
        if (capacity != 0 && gameWorld.getConnectedPlayerCount() >= capacity) {
            return GameResultCode::GAME_FULL;
        }
        // Reconectar por nombre solo no alcanza: hay que probar que somos ese jugador.
        const auto tokenIt = sessionTokens.find(playerName);
        if (tokenIt == sessionTokens.end() || sessionToken.empty() ||
            tokenIt->second != sessionToken) {
            return GameResultCode::INVALID_SESSION;
        }
        if (!gameWorld.reconnectPlayer(*existingPlayer, playerId)) {
            return GameResultCode::INVALID_OPERATION;
        }
        if (*existingPlayer != playerId) {
            senders.erase(*existingPlayer);
        }
    } else {
        if (gameWorld.getState() == GameState::PAUSED) {
            return GameResultCode::INVALID_OPERATION;
        }
        if (!gameWorld.addPlayer(playerId, playerName, appearance)) {
            return GameResultCode::GAME_FULL;
        }
        sessionTokens[playerName] = generateSessionToken();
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

GameResultCode GameLoop::convertToMultiplayer(uint16_t clientId, uint8_t maxPlayers) {
    std::lock_guard<std::mutex> lock(loopMtx);
    bool isOwner = false;
    gameWorld.withPlayer(clientId, [&](const Player& player) {
        isOwner = player.getName() == gameWorld.getGameInfo().ownerName;
    });
    if (!isOwner || !gameWorld.isPlayerConnected(clientId) ||
        gameWorld.getState() == GameState::FINISHED) {
        return GameResultCode::INVALID_OPERATION;
    }
    gameWorld.setMode(GameMode::MULTIPLAYER);
    gameWorld.setMaxPlayers(maxPlayers);
    return GameResultCode::OK;
}

bool GameLoop::onPlayerDisconnected(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(loopMtx);
    senders.erase(clientId);
    gameWorld.disconnectPlayer(clientId);
    gameWorld.cancelGiftsFor(clientId);

    if (gameWorld.getState() == GameState::ACTIVE && !gameWorld.hasConnectedPlayers()) {
        gameWorld.pause();
        gameWorld.setLastSnapshot(gameWorld.makeSnapshot());
    }
    return !gameWorld.hasConnectedPlayers();
}

void GameLoop::disconnectAndStopIfEmpty(uint16_t clientId) {
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMtx);
    if (!onPlayerDisconnected(clientId)) {
        return;
    }
    requestStop();
    join();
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

std::optional<Player> GameLoop::getPlayerCopy(uint16_t id) const {
    std::lock_guard<std::mutex> lock(loopMtx);
    std::optional<Player> copy;
    gameWorld.withPlayer(id, [&copy](const Player& player) { copy = player; });
    return copy;
}

bool GameLoop::withPlayer(uint16_t id, const std::function<void(Player&)>& fn) {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.withPlayer(id, [&fn](Player& player) { fn(player); });
}

void GameLoop::finish() {
    std::lock_guard<std::mutex> lock(loopMtx);
    gameWorld.finish();
}

std::optional<Snapshot> GameLoop::getLastSnapshot() const {
    std::lock_guard<std::mutex> lock(loopMtx);
    return gameWorld.getLastSnapshot();
}

void GameLoop::withGameWorld(const std::function<void(GameWorld&)>& fn) {
    std::lock_guard<std::mutex> lock(loopMtx);
    fn(gameWorld);
}

void GameLoop::withConstGameWorld(const std::function<void(const GameWorld&)>& fn) const {
    std::lock_guard<std::mutex> lock(loopMtx);
    fn(gameWorld);
}

void GameLoop::start() {
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMtx);
    startLocked();
}

void GameLoop::startIfNeeded() {
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMtx);
    if (is_alive()) {
        return;
    }
    join();
    startLocked();
}

void GameLoop::startLocked() {
    stopped.store(false);
    try {
        Thread::start();
    } catch (...) {
        stopped.store(true);
        throw;
    }
}

void GameLoop::requestStop() {
    if (stopped.exchange(true)) {
        return;
    }
    Thread::stop();
}

void GameLoop::stop() {
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMtx);
    requestStop();
}

void GameLoop::stopAndJoin() {
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMtx);
    requestStop();
    join();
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

        updateTick(std::min(elapsed.count(), MAX_TICK_DELTA_SECONDS));
        sendChatMessages();
        sendGiftMessages();
        sendSnapshots();
        sendDayEndMessages();
        sendNotifications();

        if (getState() == GameState::FINISHED) {
            requestStop();
            break;
        }

        std::this_thread::sleep_until(tickStart + TICK_DURATION);
    }
}

bool GameLoop::writeSaveLocked(const std::unique_lock<std::mutex>& lock) const {
    // En Release NDEBUG compila el assert out, así que el parámetro se marca como usado.
    assert(lock.owns_lock() && "writeSaveLocked requiere loopMtx tomado");
    (void)lock;
    if (saveStore == nullptr) {
        return false;
    }
    SaveData data = gameWorld.captureState();
    data.inviteCode = saveInviteCode;
    for (const auto& [playerName, token]: sessionTokens) {
        data.sessionTokens.push_back(SessionTokenSave{playerName, token});
    }
    std::sort(data.sessionTokens.begin(), data.sessionTokens.end(),
              [](const SessionTokenSave& a, const SessionTokenSave& b) {
                  return a.playerName < b.playerName;
              });
    return saveStore->save(data);
}

void GameLoop::enablePersistence(ISaveStore* store, std::string inviteCode) {
    std::lock_guard<std::mutex> lock(loopMtx);
    saveStore = store;
    saveInviteCode = std::move(inviteCode);
    if (saveStore == nullptr) {
        gameWorld.setDayEndSaveCallback(nullptr);
        return;
    }
    // El guardado se marca acá y se ejecuta en updateTick con el lock ya tomado, en vez de
    // reentrar desde el callback con un lock implícito.
    gameWorld.setDayEndSaveCallback([this](const Snapshot&) { saveRequested_ = true; });
}

bool GameLoop::saveNow() {
    std::unique_lock<std::mutex> lock(loopMtx);
    return writeSaveLocked(lock);
}

void GameLoop::restoreFromSave(const SaveData& save) {
    std::lock_guard<std::mutex> lock(loopMtx);
    gameWorld.restoreState(save);
    sessionTokens.clear();
    for (const SessionTokenSave& token: save.sessionTokens) {
        sessionTokens[token.playerName] = token.token;
    }
}

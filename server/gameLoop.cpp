#include "server/gameLoop.h"

#include <algorithm>
#include <chrono>
#include <iterator>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "server/network/NetworkLimits.h"
#include "server/network/SenderMessages/ChatMessage.h"
#include "server/network/SenderMessages/DayEndMessages.h"
#include "server/network/SenderMessages/GiftOfferMessage.h"
#include "server/network/SenderMessages/GiftResultMessage.h"
#include "server/network/SenderMessages/NotificationMessage.h"
#include "server/network/SenderMessages/SnapshotMessage.h"
#include "server/persistence/SaveData.h"
#include "server/persistence/SaveStore.h"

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
        commandQueue(static_cast<unsigned int>(NetworkLimits::MAX_PENDING_COMMANDS)) {}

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
    std::lock_guard<std::mutex> lock(loopMtx);
    const GameState state = gameWorld.getState();
    if (state == GameState::ACTIVE || state == GameState::DAY_ENDING) {
        gameWorld.updateTick(deltaTime);
    }
}

void GameLoop::sendDayEndMessages() {
    std::lock_guard<std::mutex> lock(loopMtx);
    const GameState current = gameWorld.getState();
    if (current == lastDayEndState) {
        return;
    }

    const bool wasEnding = lastDayEndState == GameState::DAY_ENDING;
    lastDayEndState = current;

    auto pushToAll = [this](const auto& makeMessage) {
        for (const auto& playerEntry: gameWorld.getPlayers()) {
            const uint16_t playerId = playerEntry.first;
            if (!gameWorld.isPlayerConnected(playerId)) {
                continue;
            }
            auto it = senders.find(playerId);
            if (it == senders.end() || !it->second) {
                continue;
            }
            try {
                it->second->try_push(makeMessage());
            } catch (const ClosedQueue&) {
                // Ignora si la cola saliente esta cerrada.
            }
        }
    };

    if (current == GameState::DAY_ENDING) {
        pushToAll([] { return std::make_unique<EndDayOkMessage>(); });
    } else if (wasEnding && current == GameState::ACTIVE) {
        const auto dayNumber = static_cast<uint16_t>(gameWorld.getCurrentDay());
        pushToAll([dayNumber] { return std::make_unique<DayEndedMessage>(dayNumber); });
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

        // Cada jugador solo recibe lo que ocurre en su zona y nivel (un jugador en la mazmorra no
        // necesita saber que hay que regar la granja).
        gameWorld.withPlayer(playerId, [&](const Player& player) {
            const MapPosition& where = player.getMapPosition();
            std::vector<Notification> relevant;
            std::copy_if(notifications.begin(), notifications.end(), std::back_inserter(relevant),
                         [&where](const Notification& notification) {
                             return notification.zone == where.zone &&
                                    notification.dungeonLevel == where.dungeonLevel;
                         });
            if (relevant.empty()) {
                return;
            }

            auto it = senders.find(playerId);
            if (it != senders.end() && it->second) {
                try {
                    it->second->try_push(std::make_unique<NotificationMessage>(relevant));
                } catch (const ClosedQueue&) {
                    // Ignora si la cola saliente esta cerrada
                }
            }
        });
    }
}

void GameLoop::sendChatMessages() {
    std::lock_guard<std::mutex> lock(loopMtx);
    const std::vector<PendingChat> chats = gameWorld.takePendingChats();

    auto pushChat = [this](uint16_t playerId, const ChatDTO& chat) {
        auto it = senders.find(playerId);
        if (it == senders.end() || !it->second) {
            return;
        }
        try {
            it->second->try_push(std::make_unique<ChatMessage>(chat));
        } catch (const ClosedQueue&) {
            // Ignora si la cola saliente esta cerrada.
        }
    };

    for (const auto& pending: chats) {
        if (!pending.recipientId.has_value()) {
            for (const auto& playerEntry: gameWorld.getPlayers()) {
                if (gameWorld.isPlayerConnected(playerEntry.first)) {
                    pushChat(playerEntry.first, pending.dto);
                }
            }
            continue;
        }

        pushChat(*pending.recipientId, pending.dto);
        if (*pending.recipientId != pending.dto.senderId) {
            pushChat(pending.dto.senderId, pending.dto);
        }
    }
}

void GameLoop::sendGiftMessages() {
    std::lock_guard<std::mutex> lock(loopMtx);

    auto pushMessage = [this](uint16_t playerId, std::unique_ptr<OutGoingMessage> message) {
        auto it = senders.find(playerId);
        if (it == senders.end() || !it->second) {
            return;
        }
        try {
            it->second->try_push(std::move(message));
        } catch (const ClosedQueue&) {
            // Ignora si la cola saliente esta cerrada.
        }
    };

    for (const auto& pending: gameWorld.takePendingGiftOffers()) {
        pushMessage(pending.targetId, std::make_unique<GiftOfferMessage>(pending.offer));
    }

    for (const auto& pending: gameWorld.takePendingGiftResults()) {
        pushMessage(pending.targetId, std::make_unique<GiftResultMessage>(pending.result));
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

GameResultCode GameLoop::convertToMultiplayer(uint16_t clientId) {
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

bool GameLoop::writeSaveLocked() const {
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

void GameLoop::enablePersistence(SaveStore* store, std::string inviteCode) {
    std::lock_guard<std::mutex> lock(loopMtx);
    saveStore = store;
    saveInviteCode = std::move(inviteCode);
    if (saveStore == nullptr) {
        gameWorld.setDayEndSaveCallback(nullptr);
        return;
    }
    // El callback de fin de día ya existía antes de la persistencia. Corre dentro de updateTick,
    // que ya tiene loopMtx: se reutiliza ese punto de extensión y se usa la versión sin lock.
    gameWorld.setDayEndSaveCallback([this](const Snapshot&) { writeSaveLocked(); });
}

bool GameLoop::saveNow() {
    std::lock_guard<std::mutex> lock(loopMtx);
    return writeSaveLocked();
}

void GameLoop::restoreFromSave(const SaveData& save) {
    std::lock_guard<std::mutex> lock(loopMtx);
    gameWorld.restoreState(save);
    sessionTokens.clear();
    for (const SessionTokenSave& token: save.sessionTokens) {
        sessionTokens[token.playerName] = token.token;
    }
}

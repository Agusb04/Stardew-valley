#include "GameLoopOutbound.h"

#include <algorithm>
#include <iterator>
#include <memory>

#include "server/model/gameWorld.h"
#include "server/network/SenderMessages/ChatMessage.h"
#include "server/network/SenderMessages/DayEndMessages.h"
#include "server/network/SenderMessages/GiftOfferMessage.h"
#include "server/network/SenderMessages/GiftResultMessage.h"
#include "server/network/SenderMessages/NotificationMessage.h"
#include "server/network/SenderMessages/OutGoingMessages.h"
#include "server/network/SenderMessages/SnapshotMessage.h"

GameLoopOutbound::GameLoopOutbound(
        GameWorld& world, std::mutex& mtx,
        std::unordered_map<uint16_t, std::shared_ptr<OutgoingQueue>>& senders,
        GameState& lastDayEndState):
        world_(world), mtx_(mtx), senders_(senders), lastDayEndState_(lastDayEndState) {}

void GameLoopOutbound::sendDayEndMessages() {
    std::lock_guard<std::mutex> lock(mtx_);
    const GameState current = world_.getState();
    if (current == lastDayEndState_) {
        return;
    }

    const bool wasEnding = lastDayEndState_ == GameState::DAY_ENDING;
    lastDayEndState_ = current;

    auto pushToAll = [this](const auto& makeMessage) {
        for (const auto& playerEntry: world_.getPlayers()) {
            const uint16_t playerId = playerEntry.first;
            if (!world_.isPlayerConnected(playerId)) {
                continue;
            }
            auto it = senders_.find(playerId);
            if (it == senders_.end() || !it->second) {
                continue;
            }
            try {
                it->second->try_push(makeMessage());
            } catch (const ClosedQueue&) {
            }
        }
    };

    if (current == GameState::DAY_ENDING) {
        pushToAll([] { return std::make_unique<EndDayOkMessage>(); });
    } else if (wasEnding && current == GameState::ACTIVE) {
        const auto dayNumber = static_cast<uint16_t>(world_.getCurrentDay());
        pushToAll([dayNumber] { return std::make_unique<DayEndedMessage>(dayNumber); });
    }
}

void GameLoopOutbound::sendSnapshots() {
    std::lock_guard<std::mutex> lock(mtx_);
    for (const auto& playerEntry: world_.getPlayers()) {
        const uint16_t playerId = playerEntry.first;
        if (world_.isPlayerConnected(playerId)) {
            auto it = senders_.find(playerId);
            if (it != senders_.end() && it->second) {
                try {
                    it->second->try_push(std::make_unique<SnapshotMessage>(
                            world_.makeSnapshot(playerId, false)));
                } catch (const ClosedQueue&) {
                }
            }
        }
    }
}

namespace {
bool isFarmAlert(const Notification& n) {
    return n.type != NotificationType::BLOOD && n.zone == MapZone::FARM;
}

bool sameAlert(const Notification& a, const Notification& b) {
    return a.type == b.type && a.position.x == b.position.x && a.position.y == b.position.y;
}

void addUnique(std::vector<Notification>& list, const Notification& n) {
    const bool exists = std::any_of(list.begin(), list.end(),
                                    [&n](const Notification& other) { return sameAlert(other, n); });
    if (!exists) {
        list.push_back(n);
    }
}
}  // namespace

void GameLoopOutbound::sendNotifications() {
    std::lock_guard<std::mutex> lock(mtx_);
    const std::vector<Notification> notifications = world_.takeNotifications();

    for (const auto& playerEntry: world_.getPlayers()) {
        const uint16_t playerId = playerEntry.first;
        if (!world_.isPlayerConnected(playerId)) {
            continue;
        }

        world_.withPlayer(playerId, [&](const Player& player) {
            const MapPosition& where = player.getMapPosition();
            const bool inFarm = where.zone == MapZone::FARM && where.dungeonLevel == 0;
            std::vector<Notification>& pendingFarm = pendingFarmAlerts_[playerId];
            std::vector<Notification> relevant;

            for (const Notification& notification: notifications) {
                if (isFarmAlert(notification)) {
                    // Aviso de la granja: se ve ahora si el jugador está en ella; si no, queda
                    // pendiente hasta que entre.
                    addUnique(inFarm ? relevant : pendingFarm, notification);
                } else if (notification.zone == where.zone &&
                           notification.dungeonLevel == where.dungeonLevel) {
                    relevant.push_back(notification);
                }
            }

            // Al entrar a la granja se entrega lo pendiente, una única vez.
            if (inFarm) {
                for (const Notification& pending: pendingFarm) {
                    addUnique(relevant, pending);
                }
                pendingFarm.clear();
            }

            if (relevant.empty()) {
                return;
            }

            auto it = senders_.find(playerId);
            if (it != senders_.end() && it->second) {
                try {
                    it->second->try_push(std::make_unique<NotificationMessage>(relevant));
                } catch (const ClosedQueue&) {
                }
            }
        });
    }
}

void GameLoopOutbound::sendChatMessages() {
    std::lock_guard<std::mutex> lock(mtx_);
    const std::vector<PendingChat> chats = world_.takePendingChats();

    auto pushChat = [this](uint16_t playerId, const ChatDTO& chat) {
        auto it = senders_.find(playerId);
        if (it == senders_.end() || !it->second) {
            return;
        }
        try {
            it->second->try_push(std::make_unique<ChatMessage>(chat));
        } catch (const ClosedQueue&) {
        }
    };

    for (const auto& pending: chats) {
        if (!pending.recipientId.has_value()) {
            for (const auto& playerEntry: world_.getPlayers()) {
                if (world_.isPlayerConnected(playerEntry.first)) {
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

void GameLoopOutbound::sendGiftMessages() {
    std::lock_guard<std::mutex> lock(mtx_);

    auto pushMessage = [this](uint16_t playerId, std::unique_ptr<OutGoingMessage> message) {
        auto it = senders_.find(playerId);
        if (it == senders_.end() || !it->second) {
            return;
        }
        try {
            it->second->try_push(std::move(message));
        } catch (const ClosedQueue&) {
        }
    };

    for (const auto& pending: world_.takePendingGiftOffers()) {
        pushMessage(pending.targetId, std::make_unique<GiftOfferMessage>(pending.offer));
    }

    for (const auto& pending: world_.takePendingGiftResults()) {
        pushMessage(pending.targetId, std::make_unique<GiftResultMessage>(pending.result));
    }
}

std::vector<std::pair<uint16_t, Snapshot>> GameLoopOutbound::makeSnapshots() const {
    std::lock_guard<std::mutex> lock(mtx_);
    std::vector<std::pair<uint16_t, Snapshot>> snapshots;
    for (const auto& playerEntry: world_.getPlayers()) {
        const uint16_t playerId = playerEntry.first;
        if (world_.isPlayerConnected(playerId)) {
            snapshots.emplace_back(playerId, world_.makeSnapshot(playerId, false));
        }
    }
    return snapshots;
}

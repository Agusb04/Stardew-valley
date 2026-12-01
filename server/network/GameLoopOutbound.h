#ifndef GAME_LOOP_OUTBOUND_H
#define GAME_LOOP_OUTBOUND_H

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/notifications/Notification.h"
#include "common/snapshots/Snapshot.h"
#include "server/gameState.h"
#include "server/network/SenderMessages/OutGoingMessages.h"

class GameWorld;

class GameLoopOutbound {
private:
    GameWorld& world_;
    std::mutex& mtx_;
    std::unordered_map<uint16_t, std::shared_ptr<OutgoingQueue>>& senders_;
    GameState& lastDayEndState_;
    // Avisos de la granja que un jugador todavía no vio porque estaba fuera de ella.
    // Se entregan una sola vez, cuando ese jugador entra a la granja.
    std::unordered_map<uint16_t, std::vector<Notification>> pendingFarmAlerts_;

public:
    GameLoopOutbound(GameWorld& world, std::mutex& mtx,
                     std::unordered_map<uint16_t, std::shared_ptr<OutgoingQueue>>& senders,
                     GameState& lastDayEndState);

    void sendDayEndMessages();
    void sendSnapshots();
    void sendNotifications();
    void sendChatMessages();
    void sendGiftMessages();
    std::vector<std::pair<uint16_t, Snapshot>> makeSnapshots() const;
};

#endif  // GAME_LOOP_OUTBOUND_H

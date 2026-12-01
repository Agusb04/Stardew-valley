#ifndef SERVER_MESSAGE_H
#define SERVER_MESSAGE_H

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "common/constants/lobby/GameInfo.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "common/messages/ChatDTO.h"
#include "common/messages/GiftDTO.h"
#include "common/notifications/Notification.h"
#include "common/snapshots/Snapshot.h"

struct LobbyResponseMsg {
    LobbyOperation operation{LobbyOperation::CREATE_GAME};
    GameResultCode code{GameResultCode::OK};
    std::optional<uint16_t> gameId;
    std::optional<std::string> inviteCode;
    std::optional<std::string> sessionToken;
    std::optional<uint8_t> maxPlayers;
    std::vector<SavedGameInfo> savedGames;
    std::optional<uint16_t> playerId;
    bool ok() const { return code == GameResultCode::OK; }
};

struct SnapshotMsg {
    Snapshot snapshot;
};

struct NotificationsMsg {
    std::vector<Notification> notifications;
};

struct ChatMsg {
    ChatDTO chat;
};

struct GiftOfferMsg {
    GiftOfferDTO offer;
};

struct GiftResultMsg {
    GiftResultDTO result;
};

struct EndDayOkMsg {};

struct DayEndedMsg {
    uint16_t dayNumber{0};
};

// Lo genera el NetworkClient (no viaja por la red) cuando se pierde la conexión.
struct ConnectionClosedMsg {
    std::string reason;
};

using ServerMessage =
        std::variant<LobbyResponseMsg, SnapshotMsg, NotificationsMsg, ChatMsg, GiftOfferMsg,
                     GiftResultMsg, EndDayOkMsg, DayEndedMsg, ConnectionClosedMsg>;

#endif  // SERVER_MESSAGE_H

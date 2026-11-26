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

// Respuesta a un pedido de lobby (crear, unirse o listar partidas).
struct LobbyResponseMsg {
    LobbyOperation operation{LobbyOperation::LIST_GAMES};
    GameResultCode code{GameResultCode::OK};
    std::optional<uint16_t> gameId;           // en CREATE_GAME y JOIN_GAME exitosos
    std::optional<std::string> inviteCode;    // solo en CREATE_GAME exitoso
    std::optional<std::string> sessionToken;  // en CREATE_GAME y JOIN_GAME exitosos
    std::optional<uint8_t> maxPlayers;        // tamaño efectivo de la partida (solo CREATE_GAME)
    std::vector<GameInfo> games;              // solo en LIST_GAMES exitoso
    std::vector<SavedGameInfo> savedGames;    // solo en LIST_SAVED_GAMES exitoso
    std::optional<uint16_t> playerId;         // en CREATE_GAME y JOIN_GAME exitosos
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

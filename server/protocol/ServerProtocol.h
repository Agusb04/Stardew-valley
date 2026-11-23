#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H
#include <string>
#include <utility>
#include <vector>

#include "common/constants/lobby/GameInfo.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/messages/ChatDTO.h"
#include "common/messages/GiftDTO.h"
#include "common/notifications/Notification.h"
#include "common/protocolo/ServerOperation.h"
#include "common/protocolo/protocol.h"
#include "common/snapshots/Snapshot.h"
class ServerProtocol: public Protocol {
private:
    void sendPlayerDTO(const PlayerDTO& player);
    void sendEntityDTO(const EntityDTO& entity);
    void sendItemDTO(const ItemDTO& item);

public:
    explicit ServerProtocol(Socket&& skt): Protocol(std::move(skt)) {}
    void sendGameList(const std::vector<GameInfo>& games);
    void sendSavedGameList(const std::vector<SavedGameInfo>& games);
    void sendGameCreated(uint16_t gameId, const std::string& inviteCode,
                         const std::string& sessionToken, uint8_t maxPlayers, uint16_t playerId);
    void sendGameJoined(uint16_t gameId, const std::string& sessionToken, uint16_t playerId);
    void sendOk();
    void sendError(GameResultCode code);
    std::string receiveStringPrefixed();
    void sendSnapshot(const Snapshot& snapshot);
    void sendNotifications(const std::vector<Notification>& notifications);
    void sendChat(const ChatDTO& chat);
    void sendGiftOffer(const GiftOfferDTO& offer);
    void sendGiftResult(const GiftResultDTO& result);
    void sendEndDayOk();
    void sendDayEnded(uint16_t dayNumber);
};
#endif

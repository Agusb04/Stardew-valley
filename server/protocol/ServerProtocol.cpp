#include "server/protocol/ServerProtocol.h"

#include <string>
#include <vector>

#include "common/snapshots/PositionScale.h"


void ServerProtocol::sendGameList(const std::vector<GameInfo>& games) {
    sendByte(static_cast<uint8_t>(GameResultCode::OK));
    sendU16(static_cast<uint16_t>(games.size()));
    for (const auto& game: games) {
        sendU16(game.id);
        sendString(game.gameName);
        sendString(game.ownerName);
        sendByte(game.isMultiplayer ? 1 : 0);
        sendByte(game.maxPlayers);
        sendByte(game.currentPlayers);
        sendString(game.mapId);
    }
}
void ServerProtocol::sendSavedGameList(const std::vector<SavedGameInfo>& games) {
    sendByte(static_cast<uint8_t>(GameResultCode::OK));
    sendU16(static_cast<uint16_t>(games.size()));
    for (const SavedGameInfo& game: games) {
        sendString(game.inviteCode);
        sendString(game.gameName);
        sendString(game.playerName);
        sendByte(game.appearance.skinIndex);
        sendByte(game.appearance.hairIndex);
        sendByte(game.appearance.hairColorIndex);
        sendByte(game.appearance.shirtIndex);
        sendByte(game.appearance.pantsIndex);
        sendByte(game.appearance.hatIndex);
        sendByte(game.appearance.accessoryIndex);
        sendByte(game.isMultiplayer ? 1 : 0);
        sendByte(game.maxPlayers);
        sendU16(game.day);
        sendByte(game.completed ? 1 : 0);
        sendU32(game.elapsedSeconds);
        sendByte(game.cheatsEnabled ? 1 : 0);
    }
}

void ServerProtocol::sendGameCreated(uint16_t gameId, const std::string& inviteCode,
                                     const std::string& sessionToken, uint8_t maxPlayers,
                                     uint16_t playerId) {
    sendByte(static_cast<uint8_t>(GameResultCode::OK));
    sendU16(gameId);
    sendString(inviteCode);
    sendString(sessionToken);
    sendByte(maxPlayers);
    sendU16(playerId);
}
void ServerProtocol::sendGameJoined(uint16_t gameId, const std::string& sessionToken,
                                    uint16_t playerId) {
    sendByte(static_cast<uint8_t>(GameResultCode::OK));
    sendU16(gameId);
    sendString(sessionToken);
    sendU16(playerId);
}
void ServerProtocol::sendOk() { sendByte(static_cast<uint8_t>(GameResultCode::OK)); }
void ServerProtocol::sendError(GameResultCode code) { sendByte(static_cast<uint8_t>(code)); }
std::string ServerProtocol::receiveStringPrefixed() {
    uint16_t largo = receiveU16();
    return receiveString(largo);
}


// METODOS SNAPSHOT
void ServerProtocol::sendSnapshot(const Snapshot& snapshot) {
    sendByte(static_cast<uint8_t>(ServerOperation::GAME_STATE_SNAP));
    sendU32(snapshot.tickId);
    sendU16(snapshot.dayNumber);
    sendByte(snapshot.hour);
    sendByte(snapshot.minute);
    sendByte(snapshot.isDayEnding ? 1 : 0);
    sendByte(snapshot.isGameWon ? 1 : 0);
    sendByte(snapshot.cheatsEnabled ? 1 : 0);
    sendString(snapshot.mapId);

    sendByte(static_cast<uint8_t>(snapshot.communityCenter.bundles.size()));
    for (const auto& bundle: snapshot.communityCenter.bundles) {
        sendByte(bundle.id);
        sendByte(bundle.completed ? 1 : 0);
        sendU32(bundle.progress);
        sendU32(bundle.required);
        sendU32(static_cast<uint32_t>(bundle.requirements.size()));
        for (const auto& requirement: bundle.requirements) {
            sendU16(requirement.itemId);
            sendByte(requirement.required);
            sendByte(requirement.donated);
            sendByte(requirement.minimumQuality);
        }
    }
    sendByte(snapshot.communityCenter.allCompleted ? 1 : 0);

    sendByte(static_cast<uint8_t>(snapshot.players.size()));
    for (const auto& player: snapshot.players) {
        sendPlayerDTO(player);
    }
    sendU16(static_cast<uint16_t>(snapshot.entities.size()));
    for (const auto& entity: snapshot.entities) {
        sendEntityDTO(entity);
    }

    sendU16(static_cast<uint16_t>(snapshot.items.size()));
    for (const auto& groundItem: snapshot.items) {
        sendItemDTO(groundItem.item);
        sendU16(groundItem.x);
        sendU16(groundItem.y);
        sendByte(groundItem.zone);
        sendByte(groundItem.dungeonLevel);
    }

    sendU16(static_cast<uint16_t>(snapshot.chests.size()));
    for (const auto& chest: snapshot.chests) {
        sendU16(chest.chestId);
        sendByte(static_cast<uint8_t>(chest.items.size()));
        for (const auto& item: chest.items) {
            sendItemDTO(item);
        }
    }
}

void ServerProtocol::sendPlayerDTO(const PlayerDTO& player) {
    sendU16(player.id);
    sendString(player.name);
    sendU16(player.x);
    sendU16(player.y);
    sendByte(player.direction);
    sendByte(player.state);
    sendU16(player.hp);
    sendU16(player.maxHp);
    sendU16(player.energy);
    sendU16(player.maxEnergy);
    sendU32(player.gold);
    sendByte(player.selectedSlot);
    sendByte(static_cast<uint8_t>(player.inventory.size()));
    for (const auto& item: player.inventory) {
        sendItemDTO(item);
    }
    sendByte(player.appearance.skinIndex);
    sendByte(player.appearance.hairIndex);
    sendByte(player.appearance.hairColorIndex);
    sendByte(player.appearance.shirtIndex);
    sendByte(player.appearance.pantsIndex);
    sendByte(player.appearance.hatIndex);
    sendByte(player.appearance.accessoryIndex);
    sendByte(player.zone);
    sendByte(player.dungeonLevel);
    sendByte(player.sleeping);
}

void ServerProtocol::sendEntityDTO(const EntityDTO& entity) {
    sendU16(entity.id);
    sendByte(entity.entityType);
    sendU16(entity.x);
    sendU16(entity.y);
    sendU16(entity.subType);
    sendByte(entity.state);
    sendByte(entity.zone);
    sendByte(entity.dungeonLevel);
}

void ServerProtocol::sendItemDTO(const ItemDTO& item) {
    sendU16(item.itemId);
    sendByte(item.count);
    sendByte(item.quality);
    sendByte(item.slot);
}

void ServerProtocol::sendNotifications(const std::vector<Notification>& notifications) {
    sendByte(static_cast<uint8_t>(ServerOperation::NOTIFICATION));
    sendU16(static_cast<uint16_t>(notifications.size()));
    for (const auto& notification: notifications) {
        sendByte(static_cast<uint8_t>(notification.type));
        sendU16(PositionScale::toCenti(notification.position.x));
        sendU16(PositionScale::toCenti(notification.position.y));
        sendByte(notification.quantity);
        sendByte(static_cast<uint8_t>(notification.zone));
        sendByte(notification.dungeonLevel);
    }
}

void ServerProtocol::sendChat(const ChatDTO& chat) {
    sendByte(static_cast<uint8_t>(ServerOperation::CHAT));
    sendU16(chat.senderId);
    sendString(chat.senderName);
    sendString(chat.text);
    sendByte(chat.isPrivate ? 1 : 0);
}

void ServerProtocol::sendGiftOffer(const GiftOfferDTO& offer) {
    sendByte(static_cast<uint8_t>(ServerOperation::GIFT_OFFER));
    sendU32(offer.giftId);
    sendU16(offer.senderId);
    sendString(offer.senderName);
    sendU16(offer.itemId);
    sendByte(offer.quantity);
    sendByte(offer.quality);
}

void ServerProtocol::sendEndDayOk() { sendByte(static_cast<uint8_t>(ServerOperation::END_DAY_OK)); }

void ServerProtocol::sendDayEnded(uint16_t dayNumber) {
    sendByte(static_cast<uint8_t>(ServerOperation::DAY_ENDED));
    sendU16(dayNumber);
}

void ServerProtocol::sendGiftResult(const GiftResultDTO& result) {
    sendByte(static_cast<uint8_t>(ServerOperation::GIFT_RESULT));
    sendU32(result.giftId);
    sendU16(result.senderId);
    sendU16(result.recipientId);
    sendU16(result.itemId);
    sendByte(result.quantity);
    sendByte(result.quality);
    sendByte(static_cast<uint8_t>(result.status));
    sendString(result.message);
}

#include "client/network/ClientProtocol.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "common/GameOperation.h"
#include "common/protocolo/ServerOperation.h"
#include "common/snapshots/PositionScale.h"
namespace {

Position toPosition(uint16_t x, uint16_t y) {
    return Position{PositionScale::toCells(x), PositionScale::toCells(y)};
}

}  // namespace

void ClientProtocol::sendListGames() { sendByte(static_cast<uint8_t>(LobbyOperation::LIST_GAMES)); }
void ClientProtocol::sendListSavedGames() {
    sendByte(static_cast<uint8_t>(LobbyOperation::LIST_SAVED_GAMES));
}

void ClientProtocol::sendConvertToMultiplayer(uint8_t maxPlayers) {
    sendByte(static_cast<uint8_t>(LobbyOperation::CONVERT_TO_MULTIPLAYER));
    sendByte(maxPlayers);
}

void ClientProtocol::sendQuitGame() { sendByte(static_cast<uint8_t>(LobbyOperation::QUIT_GAME)); }

void ClientProtocol::sendCreateGame(const std::string& gameName, const std::string& playerName,
                                    uint8_t maxPlayers, const CharacterAppearance& appearance,
                                    const std::string& mapId, bool cheatsEnabled) {
    sendByte(static_cast<uint8_t>(LobbyOperation::CREATE_GAME));
    sendString(gameName);
    sendString(playerName);
    sendByte(maxPlayers);
    sendByte(appearance.skinIndex);
    sendByte(appearance.hairIndex);
    sendByte(appearance.hairColorIndex);
    sendByte(appearance.shirtIndex);
    sendByte(appearance.pantsIndex);
    sendByte(appearance.hatIndex);
    sendByte(appearance.accessoryIndex);
    sendString(mapId);
    sendByte(cheatsEnabled ? 1 : 0);
}

void ClientProtocol::sendJoinGame(const std::string& inviteCode, const std::string& playerName,
                                  const std::string& sessionToken,
                                  const CharacterAppearance& appearance) {
    sendByte(static_cast<uint8_t>(LobbyOperation::JOIN_GAME));
    sendString(inviteCode);
    sendString(playerName);
    sendString(sessionToken);
    sendByte(appearance.skinIndex);
    sendByte(appearance.hairIndex);
    sendByte(appearance.hairColorIndex);
    sendByte(appearance.shirtIndex);
    sendByte(appearance.pantsIndex);
    sendByte(appearance.hatIndex);
    sendByte(appearance.accessoryIndex);
}

std::string ClientProtocol::receiveLengthPrefixedString() {
    const uint16_t length = receiveU16();
    return receiveString(length);
}

ServerMessage ClientProtocol::receiveMessage() {
    const auto operation = static_cast<ServerOperation>(receiveByte());
    switch (operation) {
        case ServerOperation::LOBBY_RESPONSE:
            return receiveLobbyResponse();
        case ServerOperation::GAME_STATE_SNAP:
            return SnapshotMsg{receiveSnapshot()};
        case ServerOperation::NOTIFICATION: {
            NotificationsMsg msg;
            const uint16_t count = receiveU16();
            msg.notifications.reserve(count);
            for (uint16_t i = 0; i < count; ++i) {
                Notification notification;
                notification.type = static_cast<NotificationType>(receiveByte());
                const uint16_t x = receiveU16();
                const uint16_t y = receiveU16();
                notification.position = toPosition(x, y);
                notification.quantity = receiveByte();
                notification.zone = static_cast<MapZone>(receiveByte());
                notification.dungeonLevel = receiveByte();
                msg.notifications.push_back(notification);
            }
            return msg;
        }
        case ServerOperation::CHAT: {
            ChatMsg msg;
            msg.chat.senderId = receiveU16();
            msg.chat.senderName = receiveLengthPrefixedString();
            msg.chat.text = receiveLengthPrefixedString();
            msg.chat.isPrivate = receiveByte() != 0;
            return msg;
        }
        case ServerOperation::GIFT_OFFER: {
            GiftOfferMsg msg;
            msg.offer.giftId = receiveU32();
            msg.offer.senderId = receiveU16();
            msg.offer.senderName = receiveLengthPrefixedString();
            msg.offer.itemId = receiveU16();
            msg.offer.quantity = receiveByte();
            msg.offer.quality = receiveByte();
            return msg;
        }
        case ServerOperation::GIFT_RESULT: {
            GiftResultMsg msg;
            msg.result.giftId = receiveU32();
            msg.result.senderId = receiveU16();
            msg.result.recipientId = receiveU16();
            msg.result.itemId = receiveU16();
            msg.result.quantity = receiveByte();
            msg.result.quality = receiveByte();
            msg.result.status = static_cast<GiftResultStatus>(receiveByte());
            msg.result.message = receiveLengthPrefixedString();
            return msg;
        }
        case ServerOperation::END_DAY_OK:
            return EndDayOkMsg{};
        case ServerOperation::DAY_ENDED:
            return DayEndedMsg{receiveU16()};
    }
    throw std::runtime_error("Operación desconocida del servidor: " +
                             std::to_string(static_cast<int>(operation)));
}

LobbyResponseMsg ClientProtocol::receiveLobbyResponse() {
    LobbyResponseMsg msg;
    msg.operation = static_cast<LobbyOperation>(receiveByte());
    msg.code = static_cast<GameResultCode>(receiveByte());
    if (!msg.ok()) {
        return msg;
    }

    switch (msg.operation) {
        case LobbyOperation::CREATE_GAME:
            msg.gameId = receiveU16();
            msg.inviteCode = receiveLengthPrefixedString();
            msg.sessionToken = receiveLengthPrefixedString();
            msg.maxPlayers = receiveByte();
            msg.playerId = receiveU16();
            break;
        case LobbyOperation::JOIN_GAME:
            msg.gameId = receiveU16();
            msg.sessionToken = receiveLengthPrefixedString();
            msg.playerId = receiveU16();
            break;
        case LobbyOperation::LIST_GAMES: {
            const uint16_t count = receiveU16();
            msg.games.reserve(count);
            for (uint16_t i = 0; i < count; ++i) {
                GameInfo info;
                info.id = receiveU16();
                info.gameName = receiveLengthPrefixedString();
                info.ownerName = receiveLengthPrefixedString();
                info.isMultiplayer = receiveByte() != 0;
                info.maxPlayers = receiveByte();
                info.currentPlayers = receiveByte();
                info.mapId = receiveLengthPrefixedString();
                msg.games.push_back(std::move(info));
            }
            break;
        }
        case LobbyOperation::LIST_SAVED_GAMES: {
            const uint16_t count = receiveU16();
            msg.savedGames.reserve(count);
            for (uint16_t i = 0; i < count; ++i) {
                SavedGameInfo info;
                info.inviteCode = receiveLengthPrefixedString();
                info.gameName = receiveLengthPrefixedString();
                info.playerName = receiveLengthPrefixedString();
                info.appearance.skinIndex = receiveByte();
                info.appearance.hairIndex = receiveByte();
                info.appearance.hairColorIndex = receiveByte();
                info.appearance.shirtIndex = receiveByte();
                info.appearance.pantsIndex = receiveByte();
                info.appearance.hatIndex = receiveByte();
                info.appearance.accessoryIndex = receiveByte();
                info.isMultiplayer = receiveByte() != 0;
                info.maxPlayers = receiveByte();
                info.day = receiveU16();
                info.completed = receiveByte() != 0;
                info.elapsedSeconds = receiveU32();
                info.cheatsEnabled = receiveByte() != 0;
                msg.savedGames.push_back(std::move(info));
            }
            break;
        }
        default:
            break;
    }
    return msg;
}

Snapshot ClientProtocol::receiveSnapshot() {
    Snapshot snapshot;
    snapshot.tickId = receiveU32();
    snapshot.dayNumber = receiveU16();
    snapshot.hour = receiveByte();
    snapshot.minute = receiveByte();
    snapshot.isDayEnding = receiveByte() != 0;
    snapshot.isGameWon = receiveByte() != 0;
    snapshot.cheatsEnabled = receiveByte() != 0;
    snapshot.mapId = receiveLengthPrefixedString();

    const uint8_t bundleCount = receiveByte();
    snapshot.communityCenter.bundles.reserve(bundleCount);
    for (uint8_t i = 0; i < bundleCount; ++i) {
        BundleProgressDTO bundle;
        bundle.id = receiveByte();
        bundle.completed = receiveByte() != 0;
        bundle.progress = receiveU32();
        bundle.required = receiveU32();
        const uint32_t requirementCount = receiveU32();
        for (uint32_t j = 0; j < requirementCount; ++j) {
            BundleRequirementDTO requirement;
            requirement.itemId = receiveU16();
            requirement.required = receiveByte();
            requirement.donated = receiveByte();
            requirement.minimumQuality = receiveByte();
            bundle.requirements.push_back(requirement);
        }
        snapshot.communityCenter.bundles.push_back(std::move(bundle));
    }
    snapshot.communityCenter.allCompleted = receiveByte() != 0;

    const uint8_t playerCount = receiveByte();
    snapshot.players.reserve(playerCount);
    for (uint8_t i = 0; i < playerCount; ++i) {
        snapshot.players.push_back(receivePlayerDTO());
    }

    const uint16_t entityCount = receiveU16();
    snapshot.entities.reserve(entityCount);
    for (uint16_t i = 0; i < entityCount; ++i) {
        snapshot.entities.push_back(receiveEntityDTO());
    }

    const uint16_t itemCount = receiveU16();
    snapshot.items.reserve(itemCount);
    for (uint16_t i = 0; i < itemCount; ++i) {
        GroundItemDTO groundItem;
        groundItem.item = receiveItemDTO();
        groundItem.x = receiveU16();
        groundItem.y = receiveU16();
        groundItem.zone = receiveByte();
        groundItem.dungeonLevel = receiveByte();
        snapshot.items.push_back(groundItem);
    }

    const uint16_t chestCount = receiveU16();
    snapshot.chests.reserve(chestCount);
    for (uint16_t i = 0; i < chestCount; ++i) {
        ChestDTO chest;
        chest.chestId = receiveU16();
        const uint8_t chestItemCount = receiveByte();
        chest.items.reserve(chestItemCount);
        for (uint8_t j = 0; j < chestItemCount; ++j) {
            chest.items.push_back(receiveItemDTO());
        }
        snapshot.chests.push_back(chest);
    }
    return snapshot;
}

PlayerDTO ClientProtocol::receivePlayerDTO() {
    PlayerDTO player;
    player.id = receiveU16();
    player.name = receiveLengthPrefixedString();
    player.x = receiveU16();
    player.y = receiveU16();
    player.direction = receiveByte();
    player.state = receiveByte();
    player.hp = receiveU16();
    player.maxHp = receiveU16();
    player.energy = receiveU16();
    player.maxEnergy = receiveU16();
    player.gold = receiveU32();
    player.selectedSlot = receiveByte();
    const uint8_t itemCount = receiveByte();
    player.inventory.reserve(itemCount);
    for (uint8_t i = 0; i < itemCount; ++i) {
        player.inventory.push_back(receiveItemDTO());
    }
    player.appearance.skinIndex = receiveByte();
    player.appearance.hairIndex = receiveByte();
    player.appearance.hairColorIndex = receiveByte();
    player.appearance.shirtIndex = receiveByte();
    player.appearance.pantsIndex = receiveByte();
    player.appearance.hatIndex = receiveByte();
    player.appearance.accessoryIndex = receiveByte();
    player.zone = receiveByte();
    player.dungeonLevel = receiveByte();
    player.sleeping = receiveByte();
    return player;
}

EntityDTO ClientProtocol::receiveEntityDTO() {
    EntityDTO entity;
    entity.id = receiveU16();
    entity.entityType = receiveByte();
    entity.x = receiveU16();
    entity.y = receiveU16();
    entity.subType = receiveU16();
    entity.state = receiveByte();
    entity.zone = receiveByte();
    entity.dungeonLevel = receiveByte();
    return entity;
}

ItemDTO ClientProtocol::receiveItemDTO() {
    ItemDTO item;
    item.itemId = receiveU16();
    item.count = receiveByte();
    item.quality = receiveByte();
    item.slot = receiveByte();
    return item;
}

// Implementación de envío de comandos
void ClientProtocol::sendMoveCommand(uint8_t direction, bool running) {
    sendByte(static_cast<uint8_t>(GameOperation::MOVE));
    sendByte(direction);
    sendByte(running ? 1 : 0);
}
void ClientProtocol::sendFaceDirection(uint8_t direction) {
    sendByte(static_cast<uint8_t>(GameOperation::FACE_DIRECTION));
    sendByte(direction);
}
void ClientProtocol::sendRespawn() { sendByte(static_cast<uint8_t>(GameOperation::RESPAWN)); }
void ClientProtocol::sendDropItem(uint8_t slot, uint8_t quantity) {
    sendByte(static_cast<uint8_t>(GameOperation::DROP_ITEM));
    sendByte(slot);
    sendByte(quantity);
}
void ClientProtocol::sendPlaceDecoration(uint8_t slot, uint32_t x, uint32_t y) {
    sendByte(static_cast<uint8_t>(GameOperation::PLACE_DECORATION));
    sendByte(slot);
    sendU32(x);
    sendU32(y);
}
void ClientProtocol::sendMoveDecoration(uint16_t objectId, uint8_t objectType, uint32_t x,
                                        uint32_t y) {
    sendByte(static_cast<uint8_t>(GameOperation::MOVE_DECORATION));
    sendU16(objectId);
    sendByte(objectType);
    sendU32(x);
    sendU32(y);
}
void ClientProtocol::sendRotateObject(uint16_t objectId) {
    sendByte(static_cast<uint8_t>(GameOperation::ROTATE_OBJECT));
    sendU16(objectId);
}
void ClientProtocol::sendPickupObject(uint16_t objectId, uint8_t objectType) {
    sendByte(static_cast<uint8_t>(GameOperation::PICKUP_OBJECT));
    sendU16(objectId);
    sendByte(objectType);
}
void ClientProtocol::sendInteractChest(uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot,
                                       uint8_t quantity, uint8_t action) {
    sendByte(static_cast<uint8_t>(GameOperation::INTERACT_CHEST));
    sendU16(chestId);
    sendByte(playerSlot);
    sendByte(chestSlot);
    sendByte(quantity);
    sendByte(action);
}
void ClientProtocol::sendCheat(uint8_t code, uint8_t bundle, int32_t amount) {
    sendByte(static_cast<uint8_t>(GameOperation::CHEAT_CODE));
    sendByte(code);
    sendByte(bundle);
    sendU32(static_cast<uint32_t>(amount));
}
void ClientProtocol::sendSelectSlot(uint8_t slot) {
    sendByte(static_cast<uint8_t>(GameOperation::SELECT_SLOT));
    sendByte(slot);
}
void ClientProtocol::sendInteractNPC(uint8_t poi) {
    sendByte(static_cast<uint8_t>(GameOperation::INTERACT_NPC));
    sendByte(poi);
}
void ClientProtocol::sendUseTool(uint8_t toolId) {
    sendByte(static_cast<uint8_t>(GameOperation::USE_TOOL));
    sendByte(toolId);
}
void ClientProtocol::sendPlantCrop(uint8_t cropId) {
    sendByte(static_cast<uint8_t>(GameOperation::PLANT_CROP));
    sendByte(cropId);
}
void ClientProtocol::sendHarvestCrop() {
    sendByte(static_cast<uint8_t>(GameOperation::HARVEST_CROP));
}
void ClientProtocol::sendAttack(uint8_t direction) {
    sendByte(static_cast<uint8_t>(GameOperation::ATTACK));
    sendByte(direction);
}
void ClientProtocol::sendCollectAnimalProduct() {
    sendByte(static_cast<uint8_t>(GameOperation::COLLECT_ANIMAL_PRODUCT));
}
void ClientProtocol::sendChatCommand(const std::string& command) {
    sendByte(static_cast<uint8_t>(GameOperation::CHAT_COMMAND));
    sendString(command);
}
void ClientProtocol::sendChatBroadcast(const std::string& message) {
    sendByte(static_cast<uint8_t>(GameOperation::CHAT_BROADCAST));
    sendString(message);
}
void ClientProtocol::sendChatPrivate(const std::string& recipientName, const std::string& message) {
    sendByte(static_cast<uint8_t>(GameOperation::CHAT_PRIVATE));
    sendString(recipientName);
    sendString(message);
}
void ClientProtocol::sendGiveGift(uint16_t recipientId, uint8_t slot, uint8_t quantity) {
    sendByte(static_cast<uint8_t>(GameOperation::GIVE_GIFT));
    sendU16(recipientId);
    sendByte(slot);
    sendByte(quantity);
}
void ClientProtocol::sendRespondGift(uint32_t giftId, bool accept) {
    sendByte(static_cast<uint8_t>(GameOperation::RESPOND_GIFT));
    sendU32(giftId);
    sendByte(static_cast<uint8_t>(accept));
}
void ClientProtocol::sendDonateBundleItem(uint8_t bundleId, uint8_t slot, uint8_t quantity) {
    sendByte(static_cast<uint8_t>(GameOperation::DONATE_BUNDLE_ITEM));
    sendByte(bundleId);
    sendByte(slot);
    sendByte(quantity);
}
void ClientProtocol::sendDonateMoney(uint32_t amount) {
    sendByte(static_cast<uint8_t>(GameOperation::DONATE_MONEY));
    sendU32(amount);
}
void ClientProtocol::sendSleep(bool sleeping) {
    sendByte(static_cast<uint8_t>(GameOperation::SLEEP));
    sendByte(sleeping ? 1 : 0);
}
void ClientProtocol::sendAcceptEndDay() {
    sendByte(static_cast<uint8_t>(GameOperation::ACCEPT_END_DAY));
}

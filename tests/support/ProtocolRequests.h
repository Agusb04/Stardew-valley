#ifndef TESTS_SUPPORT_PROTOCOL_REQUESTS_H
#define TESTS_SUPPORT_PROTOCOL_REQUESTS_H
#pragma once

#include <cstdint>
#include <vector>

#include "client/network/ClientProtocol.h"
#include "common/GameOperation.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "common/constants/model/BundleId.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/Tools.h"

namespace test_support {

inline std::vector<GameOperation> expectedGameOperations() {
    // No hay opcodes de compra/venta de animales: ese comercio se hace por chat con el NPC.
    return {GameOperation::MOVE,
            GameOperation::FACE_DIRECTION,
            GameOperation::RESPAWN,
            GameOperation::DROP_ITEM,
            GameOperation::PLACE_DECORATION,
            GameOperation::MOVE_DECORATION,
            GameOperation::PICKUP_OBJECT,
            GameOperation::INTERACT_CHEST,
            GameOperation::INTERACT_NPC,
            GameOperation::USE_TOOL,
            GameOperation::PLANT_CROP,
            GameOperation::HARVEST_CROP,
            GameOperation::ATTACK,
            GameOperation::COLLECT_ANIMAL_PRODUCT,
            GameOperation::CHAT_COMMAND,
            GameOperation::CHAT_BROADCAST,
            GameOperation::CHAT_PRIVATE,
            GameOperation::GIVE_GIFT,
            GameOperation::RESPOND_GIFT,
            GameOperation::DONATE_BUNDLE_ITEM,
            GameOperation::DONATE_MONEY,
            GameOperation::ACCEPT_END_DAY,
            GameOperation::SLEEP,
            GameOperation::CHEAT_CODE};
}

inline void sendEveryGameRequest(ClientProtocol& client) {
    client.sendMoveCommand(static_cast<uint8_t>(Direction::DOWN), true);
    client.sendFaceDirection(static_cast<uint8_t>(Direction::RIGHT));
    client.sendRespawn();
    client.sendDropItem(2, 3);
    client.sendPlaceDecoration(3, 10, 20);
    client.sendMoveDecoration(11, static_cast<uint8_t>(EntityType::CHEST), 30, 40);
    client.sendPickupObject(12, static_cast<uint8_t>(EntityType::DECORATION));
    client.sendInteractChest(7, 1, 2, 3, 0);
    client.sendInteractNPC(static_cast<uint8_t>(PointOfInterest::MARKET_MARNIE));
    client.sendUseTool(static_cast<uint8_t>(Tools::PICKAXE));
    client.sendPlantCrop(static_cast<uint8_t>(CropSpecies::STRAWBERRY));
    client.sendHarvestCrop();
    client.sendAttack(static_cast<uint8_t>(Direction::LEFT));
    client.sendCollectAnimalProduct();
    client.sendChatCommand("/consultar_catalogo");
    client.sendChatBroadcast("Hola mundo!");
    client.sendChatPrivate("Pedrito", "Hola Pedro!");
    client.sendGiveGift(33, 2, 1);
    client.sendRespondGift(1223, false);
    client.sendDonateBundleItem(static_cast<uint8_t>(BundleId::CROPS), 4, 20);
    client.sendDonateMoney(1234900);
    client.sendAcceptEndDay();
    client.sendSleep(true);
    client.sendCheat(1, 2, 50);
}

inline std::vector<LobbyOperation> expectedLobbyOperations() {
    return {LobbyOperation::LIST_GAMES,
            LobbyOperation::LIST_SAVED_GAMES,
            LobbyOperation::CREATE_GAME,
            LobbyOperation::JOIN_GAME,
            LobbyOperation::CONVERT_TO_MULTIPLAYER,
            LobbyOperation::QUIT_GAME};
}

inline void sendEveryLobbyRequest(ClientProtocol& client) {
    client.sendListGames();
    client.sendListSavedGames();
    client.sendCreateGame("granja", "alice", 4);
    client.sendJoinGame("ABC234", "bob", "token-bob");
    client.sendConvertToMultiplayer(4);
    client.sendQuitGame();
}

}  // namespace test_support

#endif  // TESTS_SUPPORT_PROTOCOL_REQUESTS_H

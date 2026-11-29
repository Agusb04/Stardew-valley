#ifndef TESTS_SUPPORT_TEST_DATA_H
#define TESTS_SUPPORT_TEST_DATA_H
#pragma once

#include <cstdint>
#include <string>

#include "common/constants/lobby/GameInfo.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/MapZone.h"
#include "common/snapshots/ChestDTO.h"
#include "common/snapshots/EntityDTO.h"
#include "common/snapshots/ItemDTO.h"
#include "common/snapshots/PlayerDTO.h"
#include "common/snapshots/Snapshot.h"
#include "server/lobby/LobbyResponses.h"

namespace test_support {

inline GameInfo sampleGame() {
    GameInfo info;
    info.id = 7;
    info.gameName = "granja";
    info.ownerName = "alice";
    info.isMultiplayer = true;
    info.maxPlayers = 4;
    info.currentPlayers = 2;
    info.mapId = "granja-1";
    return info;
}

inline LobbyCommandResponse createdResponse() {
    return {true,
            GameResultCode::OK,
            "OK",
            uint16_t{7},
            std::nullopt,
            std::string("ABC234"),
            std::string("token-alice"),
            uint8_t{3},
            uint16_t{5}};
}

inline LobbyCommandResponse joinedResponse() {
    return {true,         GameResultCode::OK,       "OK",         uint16_t{7}, std::nullopt,
            std::nullopt, std::string("token-bob"), std::nullopt, uint16_t{6}};
}

// Snapshot compacto: cubre los campos que se comprueban en el test de cliente/protocolo.
inline Snapshot simpleSnapshot() {
    Snapshot snapshot;
    snapshot.tickId = 99;
    snapshot.dayNumber = 3;
    snapshot.hour = 14;
    snapshot.minute = 30;
    snapshot.isDayEnding = true;
    snapshot.mapId = "granja-1";
    snapshot.communityCenter.bundles.push_back(BundleProgressDTO{2, true, 10, 12});

    PlayerDTO player;
    player.id = 5;
    player.name = "alice";
    player.x = 120;
    player.y = 340;
    player.direction = 2;
    player.state = 1;
    player.hp = 80;
    player.maxHp = 100;
    player.energy = 200;
    player.maxEnergy = 270;
    player.gold = 500;
    player.selectedSlot = 3;
    player.inventory.push_back(ItemDTO{9, 4, 2});
    player.appearance = CharacterAppearance{7, 8, 4, 9, 10, 11, 12};
    player.zone = static_cast<uint8_t>(MapZone::DUNGEON);
    player.dungeonLevel = 4;
    snapshot.players.push_back(player);

    EntityDTO entity{11, 3, 50, 60, 1, 2};
    entity.zone = static_cast<uint8_t>(MapZone::DUNGEON);
    entity.dungeonLevel = 4;
    snapshot.entities.push_back(entity);
    snapshot.items.push_back(
            GroundItemDTO{ItemDTO{21, 5, 2}, 70, 80, static_cast<uint8_t>(MapZone::FARM), 0});
    return snapshot;
}

// Snapshot con todos los tipos de DTO: se usa en el test que verifica que no se pierde ningún
// campo.
inline Snapshot richSnapshot() {
    Snapshot snapshot;
    snapshot.tickId = 777;
    snapshot.dayNumber = 12;
    snapshot.hour = 19;
    snapshot.minute = 37;
    snapshot.isDayEnding = true;
    snapshot.mapId = "mundo_prueba";

    snapshot.communityCenter.bundles.push_back({1, true, 3, 3});
    snapshot.communityCenter.bundles.push_back({2, false, 2, 5, {{401, 5, 2, 1}}});

    PlayerDTO player;
    player.id = 5;
    player.name = "alice";
    player.x = 1234;
    player.y = 567;
    player.direction = 2;
    player.state = 1;
    player.hp = 88;
    player.maxHp = 100;
    player.energy = 45;
    player.maxEnergy = 100;
    player.gold = 99999;
    player.selectedSlot = 3;
    player.inventory.push_back({501, 7, 3, 2});
    player.inventory.push_back({12, 50, 1, 5});
    player.appearance = {1, 2, 3, 4, 5, 6, 7};
    player.zone = static_cast<uint8_t>(MapZone::FARM);
    player.dungeonLevel = 3;
    player.sleeping = 1;
    snapshot.players.push_back(player);

    EntityDTO decoration;
    decoration.id = 9;
    decoration.entityType = static_cast<uint8_t>(EntityType::DECORATION);
    decoration.x = 100;
    decoration.y = 200;
    decoration.subType = static_cast<uint16_t>(515);
    decoration.state = 0;
    decoration.zone = static_cast<uint8_t>(MapZone::FARM);
    snapshot.entities.push_back(decoration);

    EntityDTO chest;
    chest.id = 10;
    chest.entityType = static_cast<uint8_t>(EntityType::CHEST);
    chest.x = 300;
    chest.y = 400;
    chest.subType = static_cast<uint16_t>(501);
    chest.state = 1;
    chest.zone = static_cast<uint8_t>(MapZone::CABIN);
    snapshot.entities.push_back(chest);

    GroundItemDTO ground;
    ground.item = {77, 4, 2, 0};
    ground.x = 321;
    ground.y = 654;
    ground.zone = static_cast<uint8_t>(MapZone::DUNGEON);
    ground.dungeonLevel = 7;
    snapshot.items.push_back(ground);

    ChestDTO held;
    held.chestId = 31;
    held.items.push_back({501, 9, 1, 0});
    held.items.push_back({80, 2, 4, 7});
    snapshot.chests.push_back(held);
    return snapshot;
}

}  // namespace test_support

#endif  // TESTS_SUPPORT_TEST_DATA_H

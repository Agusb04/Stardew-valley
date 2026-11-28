#ifndef INTERACTION_RESOLVER_H
#define INTERACTION_RESOLVER_H
#pragma once

#include <cstdint>
#include <optional>

#include "common/constants/model/EntityType.h"
#include "common/constants/model/PointOfInterest.h"

// Decisión pura del clic derecho sobre una celda. La UI arma la escena con lo que ve
// (ClientState + mapa) y ejecuta la acción; acá no hay Qt ni efectos colaterales.
struct InteractionScene {
    uint16_t x = 0;
    uint16_t y = 0;
    uint8_t direction = 0;        // dirección hacia la celda clickeada
    uint8_t animalDirection = 0;  // dirección hacia el sprite del animal
    bool groundItem = false;
    bool otherPlayer = false;
    bool hasSelectedItem = false;
    uint8_t selectedSlot = 0;
    std::optional<uint8_t> crop;
    bool decoration = false;
    bool animal = false;
    bool bed = false;
    std::optional<uint8_t> poi;
    std::optional<uint8_t> entityType;
    bool entityClosed = false;
    uint16_t entityId = 0;
};

struct Interaction {
    enum class Kind : uint8_t {
        None,
        Collect,
        Gift,
        Harvest,
        Treasure,
        OpenChest,
        Sleep,
        OpenChestShop,
        OpenMerchantShop,
        Plant,
        PlaceDecoration
    };

    Kind kind = Kind::None;
    uint8_t direction = 0;
    uint16_t entityId = 0;
    uint16_t x = 0;
    uint16_t y = 0;
    uint8_t slot = 0;
    uint8_t poi = 0;
    uint8_t crop = 0;
};

namespace InteractionResolver {

// Prioridad: ítem en suelo > jugador > animal > entidad > cama > NPC > plantar/decorar.
inline Interaction resolve(const InteractionScene& scene) {
    Interaction action;
    action.x = scene.x;
    action.y = scene.y;
    action.direction = scene.direction;
    action.slot = scene.selectedSlot;

    if (scene.groundItem) {
        action.kind = Interaction::Kind::Collect;
        return action;
    }
    // Clickear a otro jugador consume la celda incluso sin item seleccionado.
    if (scene.otherPlayer) {
        if (scene.hasSelectedItem) {
            action.kind = Interaction::Kind::Gift;
        }
        return action;
    }
    if (scene.animal) {
        action.kind = Interaction::Kind::Collect;
        action.direction = scene.animalDirection;
        return action;
    }
    if (scene.entityType.has_value()) {
        switch (static_cast<EntityType>(*scene.entityType)) {
            case EntityType::CROP:
                action.kind = Interaction::Kind::Harvest;
                return action;
            case EntityType::ANIMAL:
                action.kind = Interaction::Kind::Collect;
                return action;
            case EntityType::DUNGEON_CHEST:
                if (scene.entityClosed) {
                    action.kind = Interaction::Kind::Treasure;
                    action.entityId = scene.entityId;
                }
                return action;
            case EntityType::DUNGEON_TRAP:
                return action;
            case EntityType::CHEST:
                action.kind = Interaction::Kind::OpenChest;
                action.entityId = scene.entityId;
                return action;
            case EntityType::ENEMY:
            case EntityType::ROCK:
            case EntityType::DECORATION:
            case EntityType::SOIL:
                return action;
            case EntityType::PROJECTILE:
                break;  // no consume el clic: se evalúa lo que hay debajo.
        }
    }
    if (scene.bed) {
        action.kind = Interaction::Kind::Sleep;
        return action;
    }
    if (scene.poi.has_value()) {
        action.poi = *scene.poi;
        action.kind = *scene.poi == static_cast<uint8_t>(PointOfInterest::MARKET_ROBIN) ?
                              Interaction::Kind::OpenChestShop :
                              Interaction::Kind::OpenMerchantShop;
        return action;
    }
    if (!scene.hasSelectedItem) {
        return action;
    }
    if (scene.crop.has_value()) {
        action.kind = Interaction::Kind::Plant;
        action.crop = *scene.crop;
    } else if (scene.decoration) {
        action.kind = Interaction::Kind::PlaceDecoration;
    }
    return action;
}

}  // namespace InteractionResolver

#endif  // INTERACTION_RESOLVER_H

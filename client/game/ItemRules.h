#ifndef ITEM_RULES_H
#define ITEM_RULES_H
#pragma once

#include <QPixmap>
#include <cstdint>
#include <optional>

#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/Tools.h"
#include "render/sprites/HotbarIcon.h"
#include "render/sprites/ItemIcon.h"

// Reglas sobre ítems que comparten la hotbar y la pantalla de juego: qué se puede usar,
// plantar, colocar y cómo se dibuja el ícono con su cantidad.
namespace ItemRules {

inline std::optional<Tools> toolForItem(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::PICKAXE:
            return Tools::PICKAXE;
        case ItemId::WATERING_CAN:
            return Tools::WATERING_CAN;
        case ItemId::SHOVEL:
            return Tools::SHOVEL;
        case ItemId::SWORD:
            return Tools::SWORD;
        default:
            return std::nullopt;
    }
}

inline std::optional<uint8_t> cropForSeed(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::STRAWBERRY_SEED:
            return static_cast<uint8_t>(CropSpecies::STRAWBERRY);
        case ItemId::GREEN_ONION_SEED:
            return static_cast<uint8_t>(CropSpecies::GREEN_ONION);
        case ItemId::POTATO_SEED:
            return static_cast<uint8_t>(CropSpecies::POTATO);
        case ItemId::PUMPKIN_SEED:
            return static_cast<uint8_t>(CropSpecies::PUMPKIN);
        default:
            return std::nullopt;
    }
}

// Cofres, muebles y animales se colocan; herramientas, cama, semillas y mineral no.
inline bool isDecoration(uint16_t itemId) {
    return (itemId >= static_cast<uint16_t>(ItemId::CHEST) &&
            itemId <= static_cast<uint16_t>(ItemId::FURNITURE_LAST)) ||
           itemId == static_cast<uint16_t>(ItemId::COW) ||
           itemId == static_cast<uint16_t>(ItemId::CHICKEN);
}

// El inventario ya apila por material en el servidor; acá lo hacemos visible.
inline QPixmap hotbarIcon(uint16_t itemId, uint8_t count, uint8_t quality = 0) {
    return HotbarIcon::withCount(ItemIcon::get(itemId), count, quality);
}

}  // namespace ItemRules

#endif  // ITEM_RULES_H

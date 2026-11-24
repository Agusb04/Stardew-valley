#ifndef STARTING_LOADOUT_H
#define STARTING_LOADOUT_H

#include <array>

#include "common/constants/model/ItemId.h"

// Herramientas con las que empieza cada jugador, en el orden de la barra de acceso rápido.
inline constexpr std::array<ItemId, 4> STARTING_TOOLS = {ItemId::PICKAXE, ItemId::WATERING_CAN,
                                                         ItemId::SHOVEL, ItemId::SWORD};

#endif  // STARTING_LOADOUT_H

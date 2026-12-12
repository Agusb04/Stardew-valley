#pragma once
#include <cstdint>
#include <string>

#include "common/constants/model/ItemId.h"
#include "common/constants/model/ItemType.h"

struct ItemDefinition {
    ItemId id{};
    std::string name;            // Nombre legible (ej: "Semilla de Frutilla")
    ItemType type{};             // Categoria (SEED, CROP, MINERAL, etc.)
    std::string priceConfigKey;  // Clave en GameConfig::prices (ej: "strawberry")
    bool isTradable{false};      // true si participa del comercio (buy y/o sell)
};

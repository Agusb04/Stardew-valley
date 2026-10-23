#pragma once

#include <cstdint>

#include "common/constants/model/MineralType.h"

struct MiningResult {
    bool success{false};
    bool destroyed{false};          // True si falló el 15% de Lapislázuli
    bool triggeredOrcHorde{false};  // True si saltó el 10% de Plata
    MineralType mineral;
    uint32_t sellPrice{0};
};
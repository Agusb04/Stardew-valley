#pragma once

#include <cstdint>

enum class MineralType : uint8_t {
    COAL,    // Carbón: Alta frec, rápido, 10 oro
    LAPIS,   // Lapislázuli: Media frec, 15% rotura, 40 oro
    SILVER,  // Plata: Baja frec, 10% orcos, 50 oro
    GOLD     // Oro: Muy baja frec, solo nivel >= 5, 80 oro
};

struct MiningResult {
    bool success{false};
    bool destroyed{false};            // True si falló el 15% de Lapislázuli
    bool triggered_orc_horde{false};  // True si saltó el 10% de Plata
    MineralType mineral;
    uint32_t sell_price{0};
};
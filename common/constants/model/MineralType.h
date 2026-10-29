#ifndef MINERAL_TYPE_H
#define MINERAL_TYPE_H
#include <cstdint>

enum class MineralType : uint8_t {
    COAL,    // Carbón: Alta frec, rápido, 10 oro
    LAPIS,   // Lapislázuli: Media frec, 15% rotura, 40 oro
    SILVER,  // Plata: Baja frec, 10% orcos, 50 oro
    GOLD     // Oro: Muy baja frec, solo nivel >= 5, 80 oro
};
#endif

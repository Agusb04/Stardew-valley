#ifndef MINERAL_TYPE_H
#define MINERAL_TYPE_H
#include <cstdint>

enum class MineralType : uint8_t {
    COAL,    // Carbón: Alta frec, rápido, 10 oro
    LAPIS,   // Lapislázuli: Media frec, 15% rotura, 40 oro
    SILVER,  // Plata: Baja frec, 10% orcos, 50 oro
    GOLD     // Oro: Muy baja frec, solo nivel >= 5, 80 oro
};

// La hoja de minerales tiene cuatro etapas: montón completo, mediano, chico y pepa.
// El servidor envía la etapa en el estado de la entidad y el cliente recorta ese frame.
inline constexpr uint8_t ROCK_VISUAL_STAGES = 4;
#endif

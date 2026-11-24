#ifndef PLAYER_STATE_H
#define PLAYER_STATE_H
#include <cstdint>

enum class PlayerState : uint8_t {
    NORMAL,
    WEAKENED,     // Vida <= 20% (Efectividad reducida al 50%)
    TIRED,        // Energía <= 10% (Velocidad reducida al 50%)
    UNCONSCIOUS,  // Vida == 0 o Energía == 0 (Cae inconsciente, finaliza jornada)
    ATTACKING,    // Transitorio: el cliente dibuja el golpe con la espada
    MINING,       // Transitorio: movimiento del pico (strip MINING)
    DIGGING,      // Transitorio: movimiento de la pala (strip DIG)
    WATERING      // Transitorio: movimiento de la regadera (strip WATERING)
};
#endif

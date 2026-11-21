#ifndef MOVEMENT_LIMITS_H
#define MOVEMENT_LIMITS_H

namespace MovementLimits {
// Cada comando de movimiento avanza al jugador el equivalente a este tiempo de marcha.
inline constexpr float COMMAND_STEP_SECONDS = 0.05f;

// El jugador acumula "tiempo de movimiento" a medida que pasa el tiempo real del servidor, hasta
// este tope. Los comandos que exceden lo acumulado se descartan, así que la velocidad sostenida
// nunca supera la velocidad del jugador, sin importar cuántos comandos envíe el cliente.
inline constexpr float BUDGET_CAP_SECONDS = 0.25f;
}  // namespace MovementLimits

#endif  // MOVEMENT_LIMITS_H

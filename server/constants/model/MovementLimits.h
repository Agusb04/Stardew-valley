#ifndef MOVEMENT_LIMITS_H
#define MOVEMENT_LIMITS_H

namespace MovementLimits {
// Cada comando de movimiento avanza al jugador el equivalente a este tiempo de marcha. El cliente
// envía un comando cada 25 ms, así que 0.025 s por comando mantiene la velocidad configurada.
inline constexpr float COMMAND_STEP_SECONDS = 0.025f;

// El jugador acumula "tiempo de movimiento" a medida que pasa el tiempo real del servidor, hasta
// este tope. Los comandos que exceden lo acumulado se descartan, así que la velocidad sostenida
// nunca supera la velocidad del jugador, sin importar cuántos comandos envíe el cliente.
inline constexpr float BUDGET_CAP_SECONDS = 0.25f;

// Después de cruzar una puerta o escalera el jugador no puede moverse durante este tiempo. Sin
// este descanso, la tecla todavía apretada lo devolvería por el marcador de retorno apenas aparece.
inline constexpr float PORTAL_COOLDOWN_SECONDS = 0.45f;
}  // namespace MovementLimits

#endif  // MOVEMENT_LIMITS_H

#ifndef GAME_WORLD_QUERIES_H
#define GAME_WORLD_QUERIES_H

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

class QPoint;
class Camera;
class ClientState;
class WorldMap;
struct EntityDTO;

// Consultas puras sobre el mundo y la cámara. No poseen estado ni dibujan: son un objeto de
// consulta reutilizable por GameView y por cualquier otra UI que necesite las mismas reglas.
namespace GameWorldQueries {

std::optional<std::pair<uint16_t, uint16_t>> screenToTile(const QPoint& pos, const Camera& camera,
                                                          const ClientState* state,
                                                          int viewportWidth, int viewportHeight);
bool bedAt(const ClientState* state, const std::shared_ptr<const WorldMap>& world, uint16_t x,
           uint16_t y);
std::optional<uint8_t> npcPoiAt(const ClientState* state,
                                const std::shared_ptr<const WorldMap>& world, uint16_t x,
                                uint16_t y);
// Mueble colocado en la celda (o en una vecina, porque los sprites ocupan más de una celda).
const EntityDTO* decorationAt(const ClientState* state, uint16_t x, uint16_t y);

}  // namespace GameWorldQueries

#endif  // GAME_WORLD_QUERIES_H

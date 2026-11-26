#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/map/MapData.h"
#include "common/map/SpriteCatalog.h"

// La zona rectangular de celdas que ocupa un sprite colocado (su "huella").
struct SpriteFootprint {
    int32_t left;  // celda de arriba a la izquierda
    int32_t top;
    int32_t width;
    int32_t height;
};

// La huella de un sprite que se coloca apuntando a una celda: la celda apuntada es la de ABAJO a la
// izquierda de la huella (donde el sprite "se apoya"), así que la esquina de arriba queda
// `heightCells - 1` filas más arriba.
SpriteFootprint footprintFromBottomLeft(const SpriteDefinition& sprite, int32_t cellX,
                                        int32_t cellY);

// La parte de la huella que bloquea el paso: toda, o solo las `blockedRows` filas de abajo.
SpriteFootprint collisionFootprint(const SpriteDefinition& sprite,
                                   const SpriteFootprint& footprint);

// La celda a la que tira fuego un lanzallamas colocado en (left, top): la de al lado, en su
// dirección. Solo tiene sentido para sprites con `flameDirection`.
std::pair<int32_t, int32_t> flameTargetCell(const SpriteDefinition& sprite, int32_t left,
                                            int32_t top);

// Un marcador que un sprite crea al colocarlo, y en qué celda de la zona queda.
struct SpriteMarkerCell {
    MarkerType type;
    int32_t x;
    int32_t y;
};

// Los marcadores que crea un sprite colocado con esa huella (ver SpriteDefinition): la puerta o la
// escalera en la celda de la puerta, el de la cabaña en la esquina de arriba a la izquierda, y el
// de una cama o un comerciante en la celda de abajo a la izquierda. Vacío si el sprite no crea
// ninguno.
std::vector<SpriteMarkerCell> spriteMarkerCells(const SpriteDefinition& sprite,
                                                const SpriteFootprint& footprint);

// ¿Este marcador lo dibuja un sprite? Es verdad si algún objeto colocado en la zona crea justo ese
// marcador (mismo tipo y misma celda). Si es verdad, el marcador no se dibuja aparte: ya se ve con
// el sprite. Los marcadores puestos sin sprite (como en los mapas guardados antes) dan false.
bool markerHasSprite(const Zone& zone, const Marker& marker);

// ¿Dos objetos colocados comparten alguna celda?
bool spritesOverlap(const PlacedSprite& a, const PlacedSprite& b);

// La posición (en la lista de sprites de la zona) del objeto que cubre esa celda, o nada si no
// hay ninguno. Si hubiera varios, devuelve el último de la lista, que es el que se dibuja arriba.
std::optional<std::size_t> spriteIndexAt(const Zone& zone, int32_t x, int32_t y);

// LAS REGLAS DE POSICIÓN. Dice por qué NO se puede poner el sprite con su esquina de arriba a la
// izquierda en (left, top), o devuelve nada si se puede. Es la única función que decide esto: el
// fantasma del editor, el click que coloca y el que mueve usan esta misma, así que para ajustar
// una regla hay que tocar solo acá. Un sprite NO se puede poner si:
//   1. se sale de la zona,
//   2. se superpone con otro objeto,
//   3. pisa una celda bloqueada (incluido el borde de la zona),
//   4. es un edificio con puerta y no queda lugar para su puerta: la celda de enfrente (la de
//      abajo) tiene que estar dentro de la zona, libre de bloqueos y sin otro objeto encima.
//
// `ignore` es la posición de un objeto de la zona que hay que pasar por alto: se usa al MOVER un
// objeto, porque el lugar donde estaba no debe contar como ocupado (ni como bloqueado: un objeto
// bloquea las celdas que ocupa).
std::optional<std::string> placementProblem(const Zone& zone, const SpriteDefinition& sprite,
                                            int32_t left, int32_t top,
                                            std::optional<std::size_t> ignore);

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "common/map/MapData.h"

// La geometría del mapa mundi: dónde está cada zona exterior, cuáles se tocan y por dónde se puede
// pasar de una a otra caminando. La usan el validador y la vista del mapa mundi del editor, para
// que los dos hablen de lo mismo.

// Una zona exterior ya colocada: su esquina de arriba a la izquierda y su tamaño, en celdas del
// mapa mundi.
struct WorldRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
};

// El lado que comparten dos zonas exteriores que se tocan. (fromX, fromY) y (toX, toY) son los
// extremos del tramo compartido sobre las líneas de la grilla del mapa mundi (la línea x = 5 está
// entre las celdas 4 y 5); es un segmento horizontal o vertical y mide tantas celdas como la
// distancia entre los extremos. Dos zonas que solo se tocan en una esquina no comparten ningún
// lado.
struct Seam {
    MapZone first;
    MapZone second;
    int32_t fromX;
    int32_t fromY;
    int32_t toX;
    int32_t toY;
    int32_t openings;    // celdas enfrentadas donde se puede caminar de los dos lados
    int32_t mismatches;  // celdas enfrentadas donde solo de un lado se puede caminar
};

// ¿Se puede caminar por esa celda? Sí si está dentro de la zona y su colisión vale 0. Si las capas
// no miden lo que dice la zona devuelve false en vez de leer fuera del vector (ese problema ya se
// informa por separado).
bool isWalkableCell(const Zone& zone, int32_t x, int32_t y);

// El rectángulo de esa zona exterior en el mapa mundi, o nada si no está colocada o la zona no
// existe.
std::optional<WorldRect> placedRect(const WorldMap& map, MapZone zone);

// Todos los lados compartidos entre zonas exteriores colocadas, un Seam por cada par que se toca.
std::vector<Seam> findSeams(const WorldMap& map);

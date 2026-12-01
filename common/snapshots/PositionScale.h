#ifndef POSITION_SCALE_H
#define POSITION_SCALE_H

#include <algorithm>
#include <cstdint>

// Las posiciones de los DTOs viajan como uint16 en centi-celdas (1 celda = 100 unidades). El
// servidor simula en celdas con floats; mandar la posición truncada a celdas enteras hacía que el
// cliente viera saltos de 48 px y obligaba a interpolar con cadencias inventadas. El mapa más
// grande tiene poco más de 160 celdas, así que 65535 centi-celdas alcanzan de sobra.
namespace PositionScale {
inline constexpr float CENTI_PER_CELL = 100.0F;

inline uint16_t toCenti(float cells) {
    return static_cast<uint16_t>(std::clamp(cells * CENTI_PER_CELL, 0.0F, 65535.0F));
}

inline float toCells(uint16_t centi) { return static_cast<float>(centi) / CENTI_PER_CELL; }
}  // namespace PositionScale

#endif  // POSITION_SCALE_H

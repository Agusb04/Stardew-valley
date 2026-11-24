#ifndef SPRITE_ANCHOR_H
#define SPRITE_ANCHOR_H

// Los sprites se anclan por el centro-abajo de su posición lógica, que es el centro de una celda
// del mapa. Como el mapa dibuja cada celda desde su esquina, los pies deben caer media celda por
// debajo de la posición lógica: en el borde inferior de su celda, no en la celda de abajo.
namespace SpriteAnchor {

inline int feetY(int anchorY, int tilePx) { return anchorY + tilePx / 2; }

}  // namespace SpriteAnchor

#endif  // SPRITE_ANCHOR_H

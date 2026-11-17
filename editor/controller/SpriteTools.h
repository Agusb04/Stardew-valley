#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "common/map/SpritePlacement.h"
#include "editor/controller/ToolHandler.h"

// Las herramientas para trabajar con objetos grandes (sprites). Todas apuntan con la celda de
// ABAJO a la izquierda del objeto (ver footprintFromBottomLeft) y usan placementProblem para saber
// si la posición es válida.
//
// Un objeto bloquea el paso en las celdas que ocupa: colocarlo pinta esas celdas en la capa de
// colisión, y moverlo o borrarlo las libera. Si el objeto representa un marcador (un edificio, una
// puerta, una escalera, una cama o un comerciante), el marcador se crea, se mueve o se borra junto
// con él. Todo eso es un solo paso para deshacer.

// Coloca el sprite con ese id.
//
// Si el sprite es una puerta o una escalera suelta (no un edificio), hay que decir a dónde lleva
// con `destination`: la ventana se lo pregunta al usuario. Sin destino no se coloca nada. Los demás
// sprites (árboles, camas, comerciantes, edificios...) no lo necesitan.
class PlaceSpriteHandler: public ToolHandler {
public:
    explicit PlaceSpriteHandler(std::string spriteId,
                                std::optional<Destination> destination = std::nullopt):
            spriteId(std::move(spriteId)), destination(destination) {}

    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;

private:
    std::string spriteId;
    std::optional<Destination> destination;
};

// Mueve el objeto que está en la posición `spriteIndex` de la lista de la zona a la celda apuntada.
class MoveSpriteHandler: public ToolHandler {
public:
    explicit MoveSpriteHandler(std::size_t spriteIndex): spriteIndex(spriteIndex) {}

    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;

private:
    std::size_t spriteIndex;
};

// Borra el objeto que cubre la celda apuntada (cualquiera de sus celdas sirve), entero.
class RemoveSpriteHandler: public ToolHandler {
public:
    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;
};

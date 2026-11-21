#pragma once

#include <cstdint>
#include <memory>

#include "editor/controller/LayerId.h"
#include "editor/controller/ToolHandler.h"

// Pone un valor en una celda de una capa. Una sola clase sirve para varias herramientas:
//   - pintar un tile:       PaintHandler(LayerId::GROUND, 7)      (o OBJECTS)
//   - borrar:               PaintHandler(LayerId::OBJECTS, 0)     (0 significa "vacío")
//   - bloquear una celda:   PaintHandler(LayerId::COLLISION, 1)
//   - liberar una celda:    PaintHandler(LayerId::COLLISION, 0)
class PaintHandler: public ToolHandler {
public:
    PaintHandler(LayerId layer, uint16_t value): layer(layer), value(value) {}

    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;

private:
    LayerId layer;
    uint16_t value;
};

// Balde de pintura: cambia a `value` la celda clickeada y todas las celdas vecinas conectadas
// (arriba, abajo, izquierda, derecha) que tengan el mismo valor que ella tenía.
// Todo el relleno es un solo cambio: se deshace de una vez.
class FillHandler: public ToolHandler {
public:
    FillHandler(LayerId layer, uint16_t value): layer(layer), value(value) {}

    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;

private:
    LayerId layer;
    uint16_t value;
};

// Coloca un marcador en la celda. Se le da un marcador "modelo" con el tipo, el destino y el NPC
// ya elegidos; la herramienta le pone la posición de la celda clickeada.
// No deja poner dos marcadores en la misma celda: hay que sacar primero el que está.
class MarkerHandler: public ToolHandler {
public:
    explicit MarkerHandler(Marker prototype): prototype(prototype) {}

    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;

private:
    Marker prototype;
};

// Saca el marcador que esté en la celda clickeada.
class RemoveMarkerHandler: public ToolHandler {
public:
    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;
};

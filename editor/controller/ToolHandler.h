#pragma once

#include <cstdint>
#include <memory>

#include "editor/controller/Command.h"

// Una herramienta del editor (pintar, rellenar, poner marcador...).

// Cuando el usuario hace click en una celda, la herramienta elegida mira el mapa y decide qué
// cambio hay que hacer. NO modifica el mapa: devuelve el cambio dentro de un Command, y otra
// parte del programa (MapEditor) es la que lo ejecuta y lo guarda en el historial.
// Devuelve nullptr si no hay nada para cambiar (por ejemplo, el click cayó fuera de la zona).

class ToolHandler {
public:
    virtual ~ToolHandler() = default;

    // x e y son la celda clickeada, contada en tiles (no en píxeles); (0, 0) es la esquina de
    // arriba a la izquierda.
    virtual std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                         int32_t y) const = 0;
};

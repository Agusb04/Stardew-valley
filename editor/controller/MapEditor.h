#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "editor/controller/CommandStack.h"
#include "editor/controller/ToolHandler.h"

// El "cerebro" del editor: guarda el mapa que se está editando y su historial de cambios.
//
// La ventana (que se hará con Qt) nunca modifica el mapa directamente. Solo le dice a MapEditor
// "usá esta herramienta en esta celda" o "deshacé", y le pide el mapa para dibujarlo.
// Así toda la lógica queda acá, donde se puede probar con tests sin abrir una ventana.
class MapEditor {
public:
    explicit MapEditor(WorldMap map): world(std::move(map)) {}

    // El mapa actual, solo para leerlo (por ejemplo, para dibujarlo).
    const WorldMap& map() const { return world; }

    // Usa la herramienta en la celda (x, y) de la zona. Devuelve false si no cambió nada.
    bool use(const ToolHandler& tool, const ZoneId& zone, int32_t x, int32_t y);

    // Una "pasada" es una serie de usos seguidos que se deshacen todos juntos (por ejemplo,
    // arrastrar el mouse pintando varias celdas con el botón apretado). Se llama a beginStroke()
    // al apretar el botón y a endStroke() al soltarlo. Los cambios de la pasada se hacen en el
    // momento (se ven enseguida), pero en el historial quedan como UN solo paso.
    // Un uso suelto, sin beginStroke(), es un paso por sí mismo.
    void beginStroke();
    void endStroke();

    // Deshacer y rehacer devuelven la zona que cambió, o nada si no había nada para deshacer o
    // rehacer.
    std::optional<ZoneId> undo() { return history.undo(world); }
    std::optional<ZoneId> redo() { return history.redo(world); }
    bool canUndo() const { return history.canUndo(); }
    bool canRedo() const { return history.canRedo(); }

    // Hay cambios que todavía no se guardaron en el archivo.
    bool isModified() const { return !history.isClean(); }

    // Hay que llamarlo después de guardar el mapa en un archivo.
    void markSaved() { history.markClean(); }

private:
    WorldMap world;
    CommandStack history;

    // Mientras dura una pasada: los cambios ya hechos que todavía no se anotaron en el historial.
    bool inStroke = false;
    std::vector<std::unique_ptr<Command>> strokeCommands;
};

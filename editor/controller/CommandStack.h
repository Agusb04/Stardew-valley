#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "editor/controller/Command.h"

// El historial de cambios: lo que permite "deshacer" y "rehacer".
//
// Tiene dos listas (usadas como pilas, el último que entra es el primero que sale):
//   - undoStack: los cambios ya hechos. El último es el próximo que se deshace.
//   - redoStack: los cambios deshechos. El último es el próximo que se rehace.
//
class CommandStack {
public:
    // Hace el cambio y lo anota en el historial. Si había cambios para rehacer, se pierden:
    void execute(std::unique_ptr<Command> command, WorldMap& map);

    // Anota en el historial un comando que YA fue hecho (no lo vuelve a hacer). Se usa para las
    // pasadas del mouse, donde cada celda se aplica al momento y recién al terminar la pasada se
    // anota todo junto como un solo cambio.
    void record(std::unique_ptr<Command> command);

    // Deshace el último cambio y devuelve la zona que cambió (para poder volver a dibujarla).
    // std::optional es una "caja que puede estar vacía": si no había nada para deshacer, viene
    // vacía (std::nullopt).
    std::optional<ZoneId> undo(WorldMap& map);

    // Vuelve a hacer el último cambio deshecho y devuelve la zona que cambió, o nada si no había
    // nada para rehacer.
    std::optional<ZoneId> redo(WorldMap& map);

    bool canUndo() const { return !undoStack.empty(); }
    bool canRedo() const { return !redoStack.empty(); }

    // Anota que el mapa tal como está AHORA es el que se guardó en el archivo.
    void markClean() { cleanIndex = undoStack.size(); }

    // ¿El mapa es igual al que se guardó? Si se hacen cambios, es false; si se los deshace hasta
    // volver al momento de guardar, vuelve a ser true.
    bool isClean() const { return cleanIndex == undoStack.size(); }

private:
    std::vector<std::unique_ptr<Command>> undoStack;
    std::vector<std::unique_ptr<Command>> redoStack;

    // Cuántos cambios había hechos cuando se guardó por última vez (el mapa recién abierto cuenta
    // como guardado: 0 cambios). Queda "vacío" si ese estado ya no se puede recuperar, por ejemplo
    // si se deshizo algo después de guardar y se hizo un cambio distinto.
    std::optional<std::size_t> cleanIndex = 0;
};

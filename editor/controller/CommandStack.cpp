#include "editor/controller/CommandStack.h"

#include <utility>

void CommandStack::execute(std::unique_ptr<Command> command, WorldMap& map) {
    command->apply(map);
    record(std::move(command));
}

void CommandStack::record(std::unique_ptr<Command> command) {
    // Un cambio nuevo descarta lo que se podía rehacer. Si el estado guardado estaba entre eso
    // descartado, ya no hay forma de volver a él.
    if (cleanIndex.has_value() && *cleanIndex > undoStack.size()) {
        cleanIndex.reset();
    }
    undoStack.push_back(std::move(command));
    redoStack.clear();
}

std::optional<ZoneId> CommandStack::undo(WorldMap& map) {
    if (undoStack.empty()) {
        return std::nullopt;
    }
    // Se deshace el último cambio y pasa a la lista de "para rehacer".
    const ZoneId changedZone = undoStack.back()->zoneId();
    undoStack.back()->revert(map);
    redoStack.push_back(std::move(undoStack.back()));
    undoStack.pop_back();
    return changedZone;
}

std::optional<ZoneId> CommandStack::redo(WorldMap& map) {
    if (redoStack.empty()) {
        return std::nullopt;
    }
    // Se vuelve a hacer el último cambio deshecho y pasa de nuevo a la lista de "para deshacer".
    const ZoneId changedZone = redoStack.back()->zoneId();
    redoStack.back()->apply(map);
    undoStack.push_back(std::move(redoStack.back()));
    redoStack.pop_back();
    return changedZone;
}

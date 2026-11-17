#include "editor/controller/MapEditor.h"

#include <memory>
#include <utility>

#include "editor/controller/CompositeCommand.h"

bool MapEditor::use(const ToolHandler& tool, const ZoneId& zone, int32_t x, int32_t y) {
    // 1. La herramienta decide qué cambio hacer (o nullptr si no hay nada para cambiar).
    std::unique_ptr<Command> command = tool.use(world, zone, x, y);
    if (command == nullptr) {
        return false;
    }
    if (inStroke) {
        // 2a. En una pasada, el cambio se hace ya pero se anota recién en endStroke().
        command->apply(world);
        strokeCommands.push_back(std::move(command));
    } else {
        // 2b. Fuera de una pasada, se hace y queda anotado en el historial para poder deshacerlo.
        history.execute(std::move(command), world);
    }
    return true;
}

void MapEditor::beginStroke() {
    inStroke = true;
    strokeCommands.clear();
}

void MapEditor::endStroke() {
    if (!inStroke) {
        return;
    }
    inStroke = false;

    // Si la pasada no cambió nada, no se anota nada. Si cambió una sola cosa, se anota esa. Si
    // cambió varias, se agrupan en un solo comando para que se deshagan juntas.
    if (strokeCommands.size() == 1) {
        history.record(std::move(strokeCommands.front()));
    } else if (strokeCommands.size() > 1) {
        history.record(std::make_unique<CompositeCommand>(std::move(strokeCommands)));
    }
    strokeCommands.clear();
}

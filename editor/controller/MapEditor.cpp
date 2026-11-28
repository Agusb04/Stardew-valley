#include "editor/controller/MapEditor.h"

#include <memory>
#include <utility>

#include "editor/controller/Commands.h"

bool MapEditor::use(const ToolHandler& tool, const ZoneId& zone, int32_t x, int32_t y) {
    std::unique_ptr<Command> command = tool.use(world, zone, x, y);
    if (command == nullptr) {
        return false;
    }
    if (inStroke) {
        command->apply(world);
        strokeCommands.push_back(std::move(command));
    } else {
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

    if (strokeCommands.size() == 1) {
        history.record(std::move(strokeCommands.front()));
    } else if (strokeCommands.size() > 1) {
        history.record(std::make_unique<CompositeCommand>(std::move(strokeCommands)));
    }
    strokeCommands.clear();
}

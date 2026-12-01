#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "editor/controller/CommandStack.h"
#include "editor/controller/Tools.h"

class MapEditor {
public:
    explicit MapEditor(WorldMap map): world(std::move(map)) {}

    const WorldMap& map() const { return world; }

    bool use(const ToolHandler& tool, const ZoneId& zone, int32_t x, int32_t y);

    void beginStroke();
    void endStroke();

    std::optional<ZoneId> undo() { return history.undo(world); }
    std::optional<ZoneId> redo() { return history.redo(world); }
    bool canUndo() const { return history.canUndo(); }
    bool canRedo() const { return history.canRedo(); }

    bool isModified() const { return !history.isClean(); }

    void markSaved() { history.markClean(); }

private:
    WorldMap world;
    CommandStack history;

    bool inStroke = false;
    std::vector<std::unique_ptr<Command>> strokeCommands;
};

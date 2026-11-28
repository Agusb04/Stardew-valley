#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "editor/controller/Command.h"

class CommandStack {
public:

    void execute(std::unique_ptr<Command> command, WorldMap& map);

    void record(std::unique_ptr<Command> command);

    std::optional<ZoneId> undo(WorldMap& map);

    std::optional<ZoneId> redo(WorldMap& map);

    bool canUndo() const { return !undoStack.empty(); }
    bool canRedo() const { return !redoStack.empty(); }

    void markClean() { cleanIndex = undoStack.size(); }

    bool isClean() const { return cleanIndex == undoStack.size(); }

private:
    std::vector<std::unique_ptr<Command>> undoStack;
    std::vector<std::unique_ptr<Command>> redoStack;

    std::optional<std::size_t> cleanIndex = 0;
};

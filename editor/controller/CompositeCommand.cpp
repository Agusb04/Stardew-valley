#include "editor/controller/CompositeCommand.h"

void CompositeCommand::apply(WorldMap& map) {
    for (auto& command: commands) {
        command->apply(map);
    }
}

void CompositeCommand::revert(WorldMap& map) {
    for (auto it = commands.rbegin(); it != commands.rend(); ++it) {
        (*it)->revert(map);
    }
}

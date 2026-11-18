#ifndef HARVEST_CROP_COMMAND_H
#define HARVEST_CROP_COMMAND_H
#include <cstdint>

#include "../GameCommand.h"

class HarvestCropCommand: public GameCommand {
public:
    explicit HarvestCropCommand(uint16_t clientId): GameCommand(clientId) {}

    void execute(GameWorld& world) override;
};
#endif

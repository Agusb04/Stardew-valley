#ifndef PLANT_CROP_COMMAND_H
#define PLANT_CROP_COMMAND_H
#include <cstdint>

#include "../GameCommand.h"
#include "common/constants/model/CropSpecies.h"

class PlantCropCommand: public GameCommand {
    CropSpecies species;

public:
    PlantCropCommand(uint16_t clientId, CropSpecies species):
            GameCommand(clientId), species(species) {}

    void execute(GameWorld& world) override;
};
#endif

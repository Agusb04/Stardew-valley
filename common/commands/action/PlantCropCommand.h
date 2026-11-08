#ifndef PLANT_CROP_COMMAND_H
#define PLANT_CROP_COMMAND_H
#include <cstdint>

#include "../../constants/model/CropSpecies.h"
#include "../GameCommand.h"

class PlantCropCommand: public GameCommand {
    CropSpecies species;

public:
    PlantCropCommand(uint16_t clientId, CropSpecies species):
            GameCommand(clientId), species(species) {}

    void execute(GameWorld& world) override;
};
#endif

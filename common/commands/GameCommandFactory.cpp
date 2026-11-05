#include "GameCommandFactory.h"

#include <memory>

#include "action/AttackCommand.h"
#include "action/CollectAnimalProductCommand.h"
#include "action/HarvestCropCommand.h"
#include "action/PlantCropCommand.h"
#include "action/UseToolCommand.h"
#include "movement/MoveCommand.h"

GameCommandFactory::GameCommandFactory() {
    commands[GameOperation::MOVE] = &GameCommandFactory::createMoveCommand;
    commands[GameOperation::USE_TOOL] = &GameCommandFactory::createUseToolCommand;
    commands[GameOperation::PLANT_CROP] = &GameCommandFactory::createPlantCropCommand;
    commands[GameOperation::HARVEST_CROP] = &GameCommandFactory::createHarvestCropCommand;
    commands[GameOperation::COLLECT_ANIMAL_PRODUCT] =
            &GameCommandFactory::createCollectAnimalProductCommand;
    commands[GameOperation::ATTACK] = &GameCommandFactory::createAttackCommand;
}

std::unique_ptr<GameCommand> GameCommandFactory::createMoveCommand(uint16_t clientId,
                                                                   Protocol& protocol) {
    uint8_t direction = protocol.receiveByte();
    return std::make_unique<MoveCommand>(clientId, static_cast<Direction>(direction));
}

std::unique_ptr<GameCommand> GameCommandFactory::createUseToolCommand(uint16_t clientId,
                                                                      Protocol& protocol) {
    uint8_t tool = protocol.receiveByte();
    return std::make_unique<UseToolCommand>(clientId, static_cast<Tools>(tool));
}

std::unique_ptr<GameCommand> GameCommandFactory::createPlantCropCommand(uint16_t clientId,
                                                                        Protocol& protocol) {
    uint8_t species = protocol.receiveByte();
    return std::make_unique<PlantCropCommand>(clientId, static_cast<CropSpecies>(species));
}

std::unique_ptr<GameCommand> GameCommandFactory::createHarvestCropCommand(uint16_t clientId,
                                                                          Protocol&) {
    return std::make_unique<HarvestCropCommand>(clientId);
}

std::unique_ptr<GameCommand> GameCommandFactory::createCollectAnimalProductCommand(
        uint16_t clientId, Protocol&) {
    return std::make_unique<CollectAnimalProductCommand>(clientId);
}

std::unique_ptr<GameCommand> GameCommandFactory::createAttackCommand(uint16_t clientId,
                                                                     Protocol& protocol) {
    uint8_t direction = protocol.receiveByte();
    return std::make_unique<AttackCommand>(clientId, static_cast<Direction>(direction));
}

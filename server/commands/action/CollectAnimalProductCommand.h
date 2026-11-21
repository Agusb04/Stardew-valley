#ifndef COLLECT_ANIMAL_PRODUCT_COMMAND_H
#define COLLECT_ANIMAL_PRODUCT_COMMAND_H
#include <cstdint>

#include "../GameCommand.h"

class CollectAnimalProductCommand: public GameCommand {
public:
    explicit CollectAnimalProductCommand(uint16_t clientId): GameCommand(clientId) {}

    void execute(GameWorld& world) override;
};
#endif

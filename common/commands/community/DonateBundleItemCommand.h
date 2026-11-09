#ifndef DONATE_BUNDLE_ITEM_COMMAND_H
#define DONATE_BUNDLE_ITEM_COMMAND_H

#include <cstdint>

#include "common/commands/GameCommand.h"
#include "common/constants/model/BundleId.h"

class DonateBundleItemCommand: public GameCommand {
private:
    BundleId bundle;
    uint8_t slot;
    uint8_t quantity;

public:
    DonateBundleItemCommand(uint16_t clientId, BundleId bundle, uint8_t slot, uint8_t quantity):
            GameCommand(clientId), bundle(bundle), slot(slot), quantity(quantity) {}

    void execute(GameWorld& world) override;
};

#endif  // DONATE_BUNDLE_ITEM_COMMAND_H

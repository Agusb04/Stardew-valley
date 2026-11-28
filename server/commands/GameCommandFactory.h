#ifndef COMMAND_FACTORY_H
#define COMMAND_FACTORY_H
#include <memory>

#include "common/GameOperation.h"
#include "server/commands/CommandFactoryBase.h"
#include "server/commands/GameCommand.h"

class GameCommandFactory: public CommandFactoryBase<GameCommand, GameOperation> {
    static std::unique_ptr<GameCommand> createMoveCommand(uint16_t clientId, Protocol& protocol);
    static std::unique_ptr<GameCommand> createFaceDirectionCommand(uint16_t clientId,
                                                                   Protocol& protocol);
    static std::unique_ptr<GameCommand> createRespawnCommand(uint16_t clientId, Protocol& protocol);
    static std::unique_ptr<GameCommand> createSelectSlotCommand(uint16_t clientId,
                                                                Protocol& protocol);
    static std::unique_ptr<GameCommand> createUseToolCommand(uint16_t clientId, Protocol& protocol);
    static std::unique_ptr<GameCommand> createPlantCropCommand(uint16_t clientId,
                                                               Protocol& protocol);
    static std::unique_ptr<GameCommand> createHarvestCropCommand(uint16_t clientId,
                                                                 Protocol& protocol);
    static std::unique_ptr<GameCommand> createCollectAnimalProductCommand(uint16_t clientId,
                                                                          Protocol& protocol);
    static std::unique_ptr<GameCommand> createAttackCommand(uint16_t clientId, Protocol& protocol);
    static std::unique_ptr<GameCommand> createInteractNpcCommand(uint16_t clientId,
                                                                 Protocol& protocol);
    static std::unique_ptr<GameCommand> createDropItemCommand(uint16_t clientId,
                                                              Protocol& protocol);
    static std::unique_ptr<GameCommand> createPlaceDecorationCommand(uint16_t clientId,
                                                                     Protocol& protocol);
    static std::unique_ptr<GameCommand> createMoveDecorationCommand(uint16_t clientId,
                                                                    Protocol& protocol);
    static std::unique_ptr<GameCommand> createRotateDecorationCommand(uint16_t clientId,
                                                                      Protocol& protocol);
    static std::unique_ptr<GameCommand> createPickupObjectCommand(uint16_t clientId,
                                                                  Protocol& protocol);
    static std::unique_ptr<GameCommand> createInteractChestCommand(uint16_t clientId,
                                                                   Protocol& protocol);
    static std::unique_ptr<GameCommand> createChatCommand(uint16_t clientId, Protocol& protocol);
    static std::unique_ptr<GameCommand> createChatBroadcastCommand(uint16_t clientId,
                                                                   Protocol& protocol);
    static std::unique_ptr<GameCommand> createChatPrivateCommand(uint16_t clientId,
                                                                 Protocol& protocol);
    static std::unique_ptr<GameCommand> createGiveGiftCommand(uint16_t clientId,
                                                              Protocol& protocol);
    static std::unique_ptr<GameCommand> createRespondGiftCommand(uint16_t clientId,
                                                                 Protocol& protocol);
    static std::unique_ptr<GameCommand> createDonateBundleItemCommand(uint16_t clientId,
                                                                      Protocol& protocol);
    static std::unique_ptr<GameCommand> createDonateMoneyCommand(uint16_t clientId,
                                                                 Protocol& protocol);
    static std::unique_ptr<GameCommand> createAcceptEndDayCommand(uint16_t clientId,
                                                                  Protocol& protocol);
    static std::unique_ptr<GameCommand> createSleepCommand(uint16_t clientId, Protocol& protocol);
    static std::unique_ptr<GameCommand> createCheatCommand(uint16_t clientId, Protocol& protocol);

public:
    GameCommandFactory();
};

#endif

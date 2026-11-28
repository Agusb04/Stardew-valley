#include "GameCommandFactory.h"

#include <memory>
#include <string>
#include <utility>

#include "action/AttackCommand.h"
#include "action/CollectAnimalProductCommand.h"
#include "action/HarvestCropCommand.h"
#include "action/PlantCropCommand.h"
#include "action/RespawnCommand.h"
#include "action/SelectSlotCommand.h"
#include "action/UseToolCommand.h"
#include "chat/ChatCommand.h"
#include "cheat/CheatCommand.h"
#include "community/AcceptEndDayCommand.h"
#include "community/DonateBundleItemCommand.h"
#include "community/DonateMoneyCommand.h"
#include "community/SleepCommand.h"
#include "gift/GiveGiftCommand.h"
#include "gift/RespondGiftCommand.h"
#include "interaction/DropItemCommand.h"
#include "interaction/InteractChestCommand.h"
#include "interaction/InteractNpcCommand.h"
#include "interaction/MoveDecorationCommand.h"
#include "interaction/PickupObjectCommand.h"
#include "interaction/PlaceDecorationCommand.h"
#include "interaction/RotateDecorationCommand.h"
#include "movement/FaceDirectionCommand.h"
#include "movement/MoveCommand.h"

namespace {

std::string receiveString(Protocol& protocol) {
    return protocol.receiveString(protocol.receiveU16());
}

}  // namespace

GameCommandFactory::GameCommandFactory() {
    commands[GameOperation::MOVE] = &GameCommandFactory::createMoveCommand;
    commands[GameOperation::FACE_DIRECTION] = &GameCommandFactory::createFaceDirectionCommand;
    commands[GameOperation::RESPAWN] = &GameCommandFactory::createRespawnCommand;
    commands[GameOperation::SELECT_SLOT] = &GameCommandFactory::createSelectSlotCommand;
    commands[GameOperation::INTERACT_NPC] = &GameCommandFactory::createInteractNpcCommand;
    commands[GameOperation::DROP_ITEM] = &GameCommandFactory::createDropItemCommand;
    commands[GameOperation::PLACE_DECORATION] = &GameCommandFactory::createPlaceDecorationCommand;
    commands[GameOperation::MOVE_DECORATION] = &GameCommandFactory::createMoveDecorationCommand;
    commands[GameOperation::PICKUP_OBJECT] = &GameCommandFactory::createPickupObjectCommand;
    commands[GameOperation::ROTATE_OBJECT] = &GameCommandFactory::createRotateDecorationCommand;
    commands[GameOperation::INTERACT_CHEST] = &GameCommandFactory::createInteractChestCommand;
    commands[GameOperation::USE_TOOL] = &GameCommandFactory::createUseToolCommand;
    commands[GameOperation::PLANT_CROP] = &GameCommandFactory::createPlantCropCommand;
    commands[GameOperation::HARVEST_CROP] = &GameCommandFactory::createHarvestCropCommand;
    commands[GameOperation::COLLECT_ANIMAL_PRODUCT] =
            &GameCommandFactory::createCollectAnimalProductCommand;
    commands[GameOperation::ATTACK] = &GameCommandFactory::createAttackCommand;
    commands[GameOperation::CHAT_COMMAND] = &GameCommandFactory::createChatCommand;
    commands[GameOperation::CHAT_BROADCAST] = &GameCommandFactory::createChatBroadcastCommand;
    commands[GameOperation::CHAT_PRIVATE] = &GameCommandFactory::createChatPrivateCommand;
    commands[GameOperation::GIVE_GIFT] = &GameCommandFactory::createGiveGiftCommand;
    commands[GameOperation::RESPOND_GIFT] = &GameCommandFactory::createRespondGiftCommand;
    commands[GameOperation::DONATE_BUNDLE_ITEM] =
            &GameCommandFactory::createDonateBundleItemCommand;
    commands[GameOperation::DONATE_MONEY] = &GameCommandFactory::createDonateMoneyCommand;
    commands[GameOperation::ACCEPT_END_DAY] = &GameCommandFactory::createAcceptEndDayCommand;
    commands[GameOperation::SLEEP] = &GameCommandFactory::createSleepCommand;
    commands[GameOperation::CHEAT_CODE] = &GameCommandFactory::createCheatCommand;
}

std::unique_ptr<GameCommand> GameCommandFactory::createMoveCommand(uint16_t clientId,
                                                                   Protocol& protocol) {
    uint8_t direction = protocol.receiveByte();
    bool running = protocol.receiveByte() != 0;
    return std::make_unique<MoveCommand>(clientId, static_cast<Direction>(direction), running);
}

std::unique_ptr<GameCommand> GameCommandFactory::createFaceDirectionCommand(uint16_t clientId,
                                                                            Protocol& protocol) {
    uint8_t direction = protocol.receiveByte();
    return std::make_unique<FaceDirectionCommand>(clientId, static_cast<Direction>(direction));
}

std::unique_ptr<GameCommand> GameCommandFactory::createRespawnCommand(
        uint16_t clientId,
        // cppcheck-suppress constParameterCallback
        Protocol& protocol) {
    (void)protocol;
    return std::make_unique<RespawnCommand>(clientId);
}

std::unique_ptr<GameCommand> GameCommandFactory::createSelectSlotCommand(uint16_t clientId,
                                                                         Protocol& protocol) {
    return std::make_unique<SelectSlotCommand>(clientId, protocol.receiveByte());
}

std::unique_ptr<GameCommand> GameCommandFactory::createInteractNpcCommand(uint16_t clientId,
                                                                          Protocol& protocol) {
    uint8_t poi = protocol.receiveByte();
    return std::make_unique<InteractNpcCommand>(clientId, static_cast<PointOfInterest>(poi));
}

std::unique_ptr<GameCommand> GameCommandFactory::createDropItemCommand(uint16_t clientId,
                                                                       Protocol& protocol) {
    const uint8_t slot = protocol.receiveByte();
    const uint8_t quantity = protocol.receiveByte();
    return std::make_unique<DropItemCommand>(clientId, slot, quantity);
}

std::unique_ptr<GameCommand> GameCommandFactory::createPlaceDecorationCommand(uint16_t clientId,
                                                                              Protocol& protocol) {
    const uint8_t slot = protocol.receiveByte();
    const uint32_t x = protocol.receiveU32();
    const uint32_t y = protocol.receiveU32();
    return std::make_unique<PlaceDecorationCommand>(clientId, slot, x, y);
}

std::unique_ptr<GameCommand> GameCommandFactory::createMoveDecorationCommand(uint16_t clientId,
                                                                             Protocol& protocol) {
    const uint16_t objectId = protocol.receiveU16();
    const uint8_t objectType = protocol.receiveByte();
    const uint32_t x = protocol.receiveU32();
    const uint32_t y = protocol.receiveU32();
    return std::make_unique<MoveDecorationCommand>(clientId, objectId, objectType, x, y);
}

std::unique_ptr<GameCommand> GameCommandFactory::createRotateDecorationCommand(uint16_t clientId,
                                                                               Protocol& protocol) {
    return std::make_unique<RotateDecorationCommand>(clientId, protocol.receiveU16());
}

std::unique_ptr<GameCommand> GameCommandFactory::createPickupObjectCommand(uint16_t clientId,
                                                                           Protocol& protocol) {
    const uint16_t objectId = protocol.receiveU16();
    const uint8_t objectType = protocol.receiveByte();
    return std::make_unique<PickupObjectCommand>(clientId, objectId, objectType);
}

std::unique_ptr<GameCommand> GameCommandFactory::createInteractChestCommand(uint16_t clientId,
                                                                            Protocol& protocol) {
    const uint16_t chestId = protocol.receiveU16();
    const uint8_t playerSlot = protocol.receiveByte();
    const uint8_t chestSlot = protocol.receiveByte();
    const uint8_t quantity = protocol.receiveByte();
    const auto action = static_cast<ChestAction>(protocol.receiveByte());
    return std::make_unique<InteractChestCommand>(clientId, chestId, playerSlot, chestSlot,
                                                  quantity, action);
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

std::unique_ptr<GameCommand> GameCommandFactory::createChatCommand(uint16_t clientId,
                                                                   Protocol& protocol) {
    return std::make_unique<ChatCommand>(clientId, ChatMode::AUTO, receiveString(protocol));
}

std::unique_ptr<GameCommand> GameCommandFactory::createChatBroadcastCommand(uint16_t clientId,
                                                                            Protocol& protocol) {
    return std::make_unique<ChatCommand>(clientId, ChatMode::BROADCAST, receiveString(protocol));
}

std::unique_ptr<GameCommand> GameCommandFactory::createChatPrivateCommand(uint16_t clientId,
                                                                          Protocol& protocol) {
    std::string recipientName = receiveString(protocol);
    std::string text = receiveString(protocol);
    return std::make_unique<ChatCommand>(clientId, ChatMode::PRIVATE, std::move(text),
                                         std::move(recipientName));
}

std::unique_ptr<GameCommand> GameCommandFactory::createGiveGiftCommand(uint16_t clientId,
                                                                       Protocol& protocol) {
    uint16_t recipientId = protocol.receiveU16();
    uint8_t slot = protocol.receiveByte();
    uint8_t quantity = protocol.receiveByte();
    return std::make_unique<GiveGiftCommand>(clientId, recipientId, slot, quantity);
}

std::unique_ptr<GameCommand> GameCommandFactory::createRespondGiftCommand(uint16_t clientId,
                                                                          Protocol& protocol) {
    uint32_t giftId = protocol.receiveU32();
    bool accept = protocol.receiveByte() != 0;
    return std::make_unique<RespondGiftCommand>(clientId, giftId, accept);
}

std::unique_ptr<GameCommand> GameCommandFactory::createDonateBundleItemCommand(uint16_t clientId,
                                                                               Protocol& protocol) {
    uint8_t bundle = protocol.receiveByte();
    uint8_t slot = protocol.receiveByte();
    uint8_t quantity = protocol.receiveByte();
    return std::make_unique<DonateBundleItemCommand>(clientId, static_cast<BundleId>(bundle), slot,
                                                     quantity);
}

std::unique_ptr<GameCommand> GameCommandFactory::createDonateMoneyCommand(uint16_t clientId,
                                                                          Protocol& protocol) {
    return std::make_unique<DonateMoneyCommand>(clientId, protocol.receiveU32());
}

std::unique_ptr<GameCommand> GameCommandFactory::createSleepCommand(uint16_t clientId,
                                                                    Protocol& protocol) {
    return std::make_unique<SleepCommand>(clientId, protocol.receiveByte() != 0);
}

std::unique_ptr<GameCommand> GameCommandFactory::createAcceptEndDayCommand(uint16_t clientId,
                                                                           Protocol&) {
    return std::make_unique<AcceptEndDayCommand>(clientId);
}

std::unique_ptr<GameCommand> GameCommandFactory::createCheatCommand(uint16_t clientId,
                                                                    Protocol& protocol) {
    const auto code = static_cast<CheatCode>(protocol.receiveByte());
    const uint8_t bundle = protocol.receiveByte();
    const auto amount = static_cast<int32_t>(protocol.receiveU32());
    return std::make_unique<CheatCommand>(clientId, code, bundle, amount);
}

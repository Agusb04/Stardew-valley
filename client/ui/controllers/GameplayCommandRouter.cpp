#include "ui/controllers/GameplayCommandRouter.h"

#include <QString>
#include <cstdint>
#include <variant>

#include "client/audio/AudioManager.h"
#include "client/game/GameIntents.h"
#include "client/ui/controllers/ServerConnection.h"
#include "common/constants/model/Tools.h"
#include "common/messages/ChatInput.h"
#include "settings/AudioPreferences.h"
#include "ui/screens/game/InGameScreen.h"

GameplayCommandRouter::GameplayCommandRouter(AudioManager& audioManager, InGameScreen* screen,
                                             QObject* parent):
        QObject(parent), audioManager(audioManager), screen(screen) {}

namespace {
template <class... Ts>
struct Overloaded: Ts... {
    using Ts::operator()...;
};
template <class... Ts>
Overloaded(Ts...) -> Overloaded<Ts...>;
}  // namespace

void GameplayCommandRouter::wire(ServerConnection* connection) {
    this->connection = connection;

    connect(screen, &InGameScreen::worldCommand, this, [this](const WorldCommand& command) {
        std::visit(Overloaded{
                           [this](const MoveCmd& cmd) {
                               this->connection->move(cmd.direction, cmd.running);
                           },
                           [this](const ToolCmd& cmd) {
                               if (cmd.toolId == static_cast<uint8_t>(Tools::WATERING_CAN)) {
                                   audioManager.playSound(SoundEffect::WATERING_CAN);
                               } else {
                                   audioManager.playSound(SoundEffect::TOOL_USE);
                               }
                               this->connection->face(cmd.direction);
                               this->connection->useTool(cmd.toolId);
                           },
                           [this](const AttackCmd& cmd) {
                               audioManager.playSound(SoundEffect::ATTACK);
                               this->connection->attack(cmd.direction);
                           },
                           [this](const HarvestCmd& cmd) {
                               audioManager.playSound(SoundEffect::HARVEST_CROP);
                               this->connection->face(cmd.direction);
                               this->connection->harvestCrop();
                           },
                           [this](const CollectCmd& cmd) {
                               audioManager.playSound(SoundEffect::COLLECT_ANIMAL_PRODUCT);
                               this->connection->face(cmd.direction);
                               this->connection->collectAnimalProduct();
                           },
                           [this](const PlantCmd& cmd) {
                               audioManager.playSound(SoundEffect::PLANT_CROP);
                               this->connection->face(cmd.direction);
                               this->connection->plantCrop(cmd.cropId);
                           },
                           [this](const PlaceDecorationCmd& cmd) {
                               audioManager.playSound(SoundEffect::PLACE_DECORATION);
                               this->connection->placeDecoration(cmd.slot, cmd.x, cmd.y);
                           },
                           [this](const MoveDecorationCmd& cmd) {
                               audioManager.playSound(SoundEffect::PLACE_DECORATION);
                               this->connection->moveDecoration(cmd.objectId, cmd.objectType, cmd.x,
                                                                cmd.y);
                           },
                           [this](const RotateObjectCmd& cmd) {
                               audioManager.playSound(SoundEffect::PLACE_DECORATION);
                               this->connection->rotateObject(cmd.objectId);
                           },
                           [this](const PickupObjectCmd& cmd) {
                               this->connection->pickupObject(cmd.objectId, cmd.objectType);
                           },
                           [this](const NpcCmd& cmd) {
                               audioManager.playSound(SoundEffect::NPC_INTERACT);
                               this->connection->interactNpc(cmd.poi);
                           },
                           [this](const TreasureCmd& cmd) {
                               this->connection->interactChest(cmd.chestId, 0, 0, 1, 1);
                               audioManager.playSound(SoundEffect::CHEST_OPEN);
                           },
                           [this](const ChestTransferCmd& cmd) {
                               audioManager.playSound(SoundEffect::CHEST_OPEN);
                               this->connection->interactChest(cmd.chestId, cmd.playerSlot,
                                                               cmd.chestSlot, cmd.quantity,
                                                               cmd.action);
                           },
                           [this](const SleepCmd& cmd) { this->connection->sleep(cmd.sleeping); },
                           [this](const RespawnCmd&) { this->connection->respawn(); },
                   },
                   command);
    });

    connect(screen, &InGameScreen::inventoryCommand, this, [this](const InventoryCommand& command) {
        std::visit(Overloaded{
                           [this](const SelectSlotCmd& cmd) {
                               audioManager.playSound(SoundEffect::SELECT_SLOT);
                               this->connection->selectSlot(cmd.slot);
                           },
                           [this](const DropCmd& cmd) {
                               this->connection->dropItem(cmd.slot, cmd.quantity);
                           },
                   },
                   command);
    });

    connect(screen, &InGameScreen::socialCommand, this, [this](const SocialCommand& command) {
        std::visit(
                Overloaded{
                        [this](const ChatCmd& cmd) {
                            const ChatInput input = ChatInput::parse(cmd.text.toStdString());
                            switch (input.kind) {
                                case ChatInput::Kind::Command:
                                    this->connection->chatCommand(input.text);
                                    break;
                                case ChatInput::Kind::Private:
                                    this->connection->chatPrivate(input.recipient, input.text);
                                    break;
                                case ChatInput::Kind::Broadcast:
                                    this->connection->chatBroadcast(input.text);
                                    break;
                                case ChatInput::Kind::Invalid:
                                    break;
                            }
                        },
                        [this](const CheatCmd& cmd) {
                            this->connection->cheat(cmd.code, cmd.bundle, cmd.amount);
                        },
                        [this](const ConvertCmd& cmd) {
                            this->connection->convertToMultiplayer(cmd.maxPlayers);
                        },
                        [this](const VolumesCmd& cmd) {
                            AudioPreferences::setSoundVolume(audioManager, cmd.sound);
                            AudioPreferences::setMusicVolume(audioManager, cmd.music);
                        },
                        [this](const DonateCmd& cmd) {
                            this->connection->donateBundleItem(cmd.bundle, cmd.slot, cmd.quantity);
                        },
                        [this](const MoneyCmd& cmd) { this->connection->donateMoney(cmd.amount); },
                        [this](const GiftCmd& cmd) {
                            this->connection->giveGift(cmd.recipientId, cmd.slot, cmd.quantity);
                        },
                        [this](const GiftAnswerCmd& cmd) {
                            this->connection->respondGift(cmd.giftId, cmd.accept);
                        },
                        [this](const EndDayCmd&) { this->connection->acceptEndDay(); },
                },
                command);
    });

    // Respuestas del servidor hacia la pantalla (no son intents del jugador).
    connect(connection, &ServerConnection::endDayOkReceived, this,
            [this]() { audioManager.playSound(SoundEffect::END_DAY); });
    connect(connection, &ServerConnection::notificationsReceived, screen,
            &InGameScreen::showNotifications);
    connect(connection, &ServerConnection::chatReceived, screen, &InGameScreen::showChat);
    connect(connection, &ServerConnection::giftOfferReceived, screen, &InGameScreen::showGiftOffer);
    connect(connection, &ServerConnection::giftResultReceived, screen,
            &InGameScreen::showGiftResult);
    connect(connection, &ServerConnection::endDayOkReceived, screen, &InGameScreen::showEndDayOk);
    connect(connection, &ServerConnection::dayEndedReceived, screen, &InGameScreen::showDayEnded);
}

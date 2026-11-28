#include "GameplayCommandRouter.h"

#include <QString>
#include <cstdint>

#include "client/audio/AudioManager.h"
#include "client/network/ServerConnection.h"
#include "common/constants/model/Tools.h"
#include "common/messages/ChatInput.h"
#include "ui/screens/game/InGameScreen.h"
#include "ui/utils/ClientSettings.h"

GameplayCommandRouter::GameplayCommandRouter(AudioManager& audioManager, InGameScreen* screen,
                                             QObject* parent):
        QObject(parent), audioManager(audioManager), screen(screen) {}

void GameplayCommandRouter::wire(ServerConnection* connection) {
    this->connection = connection;
    connect(screen, &InGameScreen::moveRequested, connection, &ServerConnection::move);
    connect(screen, &InGameScreen::selectSlotRequested, this, [this](uint8_t slot) {
        this->audioManager.playSound(SoundEffect::SELECT_SLOT);
        this->connection->selectSlot(slot);
    });
    connect(screen, &InGameScreen::toolRequested, this, [this](uint8_t tool, uint8_t direction) {
        if (tool == static_cast<uint8_t>(Tools::WATERING_CAN)) {
            this->audioManager.playSound(SoundEffect::WATERING_CAN);
        } else {
            this->audioManager.playSound(SoundEffect::TOOL_USE);
        }
        this->connection->face(direction);
        this->connection->useTool(tool);
    });
    connect(screen, &InGameScreen::attackRequested, this, [this](uint8_t direction) {
        this->audioManager.playSound(SoundEffect::ATTACK);
        this->connection->attack(direction);
    });
    connect(screen, &InGameScreen::harvestRequested, this, [this](uint8_t direction) {
        this->audioManager.playSound(SoundEffect::HARVEST_CROP);
        this->connection->face(direction);
        this->connection->harvestCrop();
    });
    connect(screen, &InGameScreen::collectRequested, this, [this](uint8_t direction) {
        this->audioManager.playSound(SoundEffect::COLLECT_ANIMAL_PRODUCT);
        this->connection->face(direction);
        this->connection->collectAnimalProduct();
    });
    connect(screen, &InGameScreen::plantRequested, this, [this](uint8_t crop, uint8_t direction) {
        this->audioManager.playSound(SoundEffect::PLANT_CROP);
        this->connection->face(direction);
        this->connection->plantCrop(crop);
    });
    connect(screen, &InGameScreen::decorationRequested, this,
            [this](uint8_t slot, uint16_t x, uint16_t y) {
                this->audioManager.playSound(SoundEffect::PLACE_DECORATION);
                this->connection->placeDecoration(slot, x, y);
            });
    connect(screen, &InGameScreen::decorationMoveRequested, this,
            [this](uint16_t objectId, uint8_t objectType, uint16_t x, uint16_t y) {
                this->audioManager.playSound(SoundEffect::PLACE_DECORATION);
                this->connection->moveDecoration(objectId, objectType, x, y);
            });
    connect(screen, &InGameScreen::objectPickupRequested, this,
            [this](uint16_t objectId, uint8_t objectType) {
                this->connection->pickupObject(objectId, objectType);
            });
    connect(screen, &InGameScreen::npcRequested, this, [this](uint8_t poi) {
        this->audioManager.playSound(SoundEffect::NPC_INTERACT);
        this->connection->interactNpc(poi);
    });
    connect(screen, &InGameScreen::treasureRequested, this, [this](uint16_t chestId) {
        this->connection->interactChest(chestId, 0, 0, 1, 1);
        this->audioManager.playSound(SoundEffect::CHEST_OPEN);
    });
    connect(screen, &InGameScreen::chestRequested, this,
            [this](uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot, uint8_t quantity,
                   uint8_t action) {
                this->audioManager.playSound(SoundEffect::CHEST_OPEN);
                this->connection->interactChest(chestId, playerSlot, chestSlot, quantity, action);
            });
    connect(screen, &InGameScreen::cheatRequested, connection, &ServerConnection::cheat);
    connect(connection, &ServerConnection::endDayOkReceived, this,
            [this]() { this->audioManager.playSound(SoundEffect::END_DAY); });
    connect(connection, &ServerConnection::notificationsReceived, screen,
            &InGameScreen::showNotifications);
    connect(connection, &ServerConnection::chatReceived, screen, &InGameScreen::showChat);
    connect(connection, &ServerConnection::giftOfferReceived, screen, &InGameScreen::showGiftOffer);
    connect(connection, &ServerConnection::giftResultReceived, screen,
            &InGameScreen::showGiftResult);
    connect(connection, &ServerConnection::endDayOkReceived, screen, &InGameScreen::showEndDayOk);
    connect(connection, &ServerConnection::dayEndedReceived, screen, &InGameScreen::showDayEnded);
    connect(screen, &InGameScreen::chatSubmitted, this, [this](const QString& text) {
        const ChatInput input = ChatInput::parse(text.toStdString());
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
    });
    connect(screen, &InGameScreen::dropRequested, this,
            [this](uint8_t slot, uint8_t quantity) { this->connection->dropItem(slot, quantity); });
    connect(screen, &InGameScreen::convertRequested, connection,
            &ServerConnection::convertToMultiplayer);
    connect(screen, &InGameScreen::volumesChanged, this, [this](int sound, int music) {
        this->audioManager.setSoundVolume(static_cast<uint8_t>(sound));
        this->audioManager.setMusicVolume(static_cast<uint8_t>(music));
        ClientSettings::setSoundVolume(sound);
        ClientSettings::setMusicVolume(music);
    });
    connect(screen, &InGameScreen::donateRequested, connection,
            &ServerConnection::donateBundleItem);
    connect(screen, &InGameScreen::moneyRequested, connection, &ServerConnection::donateMoney);
    connect(screen, &InGameScreen::giftRequested, connection, &ServerConnection::giveGift);
    connect(screen, &InGameScreen::giftAnswered, connection, &ServerConnection::respondGift);
    connect(screen, &InGameScreen::endDayAccepted, connection, &ServerConnection::acceptEndDay);
    connect(screen, &InGameScreen::sleepRequested, connection, &ServerConnection::sleep);
    connect(screen, &InGameScreen::respawnRequested, connection, &ServerConnection::respawn);
}

#ifndef GAME_INTENTS_H
#define GAME_INTENTS_H

#include <QString>
#include <cstdint>
#include <variant>

// Intents del jugador. InGameScreen los emite y GameplayCommandRouter los despacha con
// std::visit: tres señales tipadas reemplazan a más de veinte señales sueltas.

struct MoveCmd {
    uint8_t direction{0};
    bool running{false};
};
struct ToolCmd {
    uint8_t toolId{0};
    uint8_t direction{0};
};
struct AttackCmd {
    uint8_t direction{0};
};
struct HarvestCmd {
    uint8_t direction{0};
};
struct CollectCmd {
    uint8_t direction{0};
};
struct PlantCmd {
    uint8_t cropId{0};
    uint8_t direction{0};
};
struct PlaceDecorationCmd {
    uint8_t slot{0};
    uint16_t x{0};
    uint16_t y{0};
};
struct MoveDecorationCmd {
    uint16_t objectId{0};
    uint8_t objectType{0};
    uint16_t x{0};
    uint16_t y{0};
};
struct RotateObjectCmd {
    uint16_t objectId{0};
};
struct PickupObjectCmd {
    uint16_t objectId{0};
    uint8_t objectType{0};
};
struct NpcCmd {
    uint8_t poi{0};
};
struct TreasureCmd {
    uint16_t chestId{0};
};
struct ChestTransferCmd {
    uint16_t chestId{0};
    uint8_t playerSlot{0};
    uint8_t chestSlot{0};
    uint8_t quantity{0};
    uint8_t action{0};
};
struct SleepCmd {
    bool sleeping{false};
};
struct RespawnCmd {};

using WorldCommand =
        std::variant<MoveCmd, ToolCmd, AttackCmd, HarvestCmd, CollectCmd, PlantCmd,
                     PlaceDecorationCmd, MoveDecorationCmd, RotateObjectCmd, PickupObjectCmd,
                     NpcCmd, TreasureCmd, ChestTransferCmd, SleepCmd, RespawnCmd>;

struct SelectSlotCmd {
    uint8_t slot{0};
};
struct DropCmd {
    uint8_t slot{0};
    uint8_t quantity{0};
};

using InventoryCommand = std::variant<SelectSlotCmd, DropCmd>;

struct ChatCmd {
    QString text;
};
struct CheatCmd {
    uint8_t code{0};
    uint8_t bundle{0};
    int32_t amount{0};
};
struct ConvertCmd {
    uint8_t maxPlayers{0};
};
struct VolumesCmd {
    int sound{0};
    int music{0};
};
struct DonateCmd {
    uint8_t bundle{0};
    uint8_t slot{0};
    uint8_t quantity{0};
};
struct MoneyCmd {
    uint32_t amount{0};
};
struct GiftCmd {
    uint16_t recipientId{0};
    uint8_t slot{0};
    uint8_t quantity{0};
};
struct GiftAnswerCmd {
    uint32_t giftId{0};
    bool accept{false};
};
struct EndDayCmd {};

using SocialCommand = std::variant<ChatCmd, CheatCmd, ConvertCmd, VolumesCmd, DonateCmd, MoneyCmd,
                                   GiftCmd, GiftAnswerCmd, EndDayCmd>;

#endif  // GAME_INTENTS_H

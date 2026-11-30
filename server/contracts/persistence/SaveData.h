#ifndef SAVE_DATA_H
#define SAVE_DATA_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Estado de una partida tal como se guarda en disco. Son structs planas (solo números, strings y
// vectores): no dependen del modelo, así el formato queda separado de las clases del servidor.
// Los enums viajan como su valor numérico.

inline constexpr uint32_t SAVE_FORMAT_VERSION = 2;

struct ItemSave {
    uint16_t id{0};
    std::string name;
    uint8_t type{0};
    bool isTool{false};
    uint8_t quality{0};
    uint8_t quantity{1};

    bool operator==(const ItemSave&) const = default;
};

struct InventorySlotSave {
    uint8_t slot{0};
    ItemSave item;

    bool operator==(const InventorySlotSave&) const = default;
};

struct PlayerSave {
    std::string name;
    uint8_t zone{0};
    uint8_t dungeonLevel{0};
    float x{0.0f};
    float y{0.0f};
    float maxHealth{0.0f};
    float health{0.0f};
    float maxEnergy{0.0f};
    float energy{0.0f};
    float weaponDamage{0.0f};
    float movementSpeed{0.0f};
    uint8_t facing{0};
    uint32_t gold{0};
    uint8_t skinIndex{0};
    uint8_t hairIndex{0};
    uint8_t hairColorIndex{0};
    uint8_t shirtIndex{0};
    uint8_t pantsIndex{0};
    uint8_t hatIndex{0};
    uint8_t accessoryIndex{0};
    uint8_t selectedSlot{0};
    bool unconscious{false};
    bool readyForNextDay{false};
    std::vector<InventorySlotSave> inventory;

    bool operator==(const PlayerSave&) const = default;
};

struct CropSave {
    uint16_t id{0};
    uint8_t species{0};
    uint8_t state{0};
    uint8_t currentWaterToday{0};
    uint8_t currentGrowthDays{0};
    uint16_t hoursWaitingForWater{0};
    uint16_t hoursWaitingForHarvest{0};

    bool operator==(const CropSave&) const = default;
};

struct TileSave {
    float x{0.0f};
    float y{0.0f};
    uint8_t soil{0};
    std::optional<CropSave> crop;

    bool operator==(const TileSave&) const = default;
};

struct AnimalSave {
    uint16_t id{0};
    uint8_t type{0};
    float x{0.0f};
    float y{0.0f};
    uint8_t daysSinceLastProduction{0};
    bool productReady{false};

    bool operator==(const AnimalSave&) const = default;
};

struct DroppedProductSave {
    uint8_t producer{0};
    float x{0.0f};
    float y{0.0f};
    uint32_t quantity{0};

    bool operator==(const DroppedProductSave&) const = default;
};

struct FarmSave {
    std::vector<TileSave> tiles;
    std::vector<AnimalSave> animals;
    std::vector<DroppedProductSave> droppedProducts;
    uint16_t nextCropId{1};
    uint16_t nextAnimalId{1};
    float hourAccumulatorSeconds{0.0f};

    bool operator==(const FarmSave&) const = default;
};

struct BundleSave {
    uint8_t id{0};
    bool completed{false};
    uint32_t progress{0};
    // Cantidad donada por requisito, en el orden de `requirements` del bundle.
    std::vector<uint8_t> donated;

    bool operator==(const BundleSave&) const = default;
};

struct VampirePairSave {
    uint8_t level{0};
    uint16_t idA{0};
    uint16_t idB{0};
    bool male{false};
    bool female{false};

    bool operator==(const VampirePairSave&) const = default;
};

struct HordeKillsSave {
    uint16_t hordeId{0};
    uint8_t kills{0};

    bool operator==(const HordeKillsSave&) const = default;
};

struct CommunityCenterSave {
    std::vector<BundleSave> bundles;
    std::vector<uint8_t> skeletonLevels;
    std::vector<VampirePairSave> vampirePairs;
    std::vector<HordeKillsSave> orcKills;
    bool skullSurvived{false};
    bool marketRewardPending{false};
    bool marketRewardActive{false};
    uint32_t marketRewardDay{0};

    bool operator==(const CommunityCenterSave&) const = default;
};

struct GroundItemSave {
    ItemSave item;
    uint8_t zone{0};
    uint8_t dungeonLevel{0};
    float x{0.0f};
    float y{0.0f};

    bool operator==(const GroundItemSave&) const = default;
};

// Cofres y decoraciones: itemId == CHEST identifica al cofre.
struct PlacedObjectSave {
    uint16_t id{0};
    uint16_t itemId{0};
    float x{0.0f};
    float y{0.0f};
    // MapZone donde está colocado (0 = granja, que es lo que tienen los guardados viejos).
    uint8_t zone{0};
    // Mueble espejado (los guardados viejos no lo tienen: sin espejar).
    bool flipped{false};
    // Contenido del cofre (vacío para decoraciones y cofres viejos sin este campo).
    std::vector<InventorySlotSave> items;

    bool operator==(const PlacedObjectSave&) const = default;
};

struct GameMetaSave {
    std::string gameName;
    std::string ownerName;
    uint8_t mode{0};
    uint8_t maxPlayers{0};
    std::string mapId{"default"};
    bool cheatsEnabled{true};

    bool operator==(const GameMetaSave&) const = default;
};

struct ClockSave {
    uint32_t day{1};
    float dayTimeSeconds{0.0f};

    bool operator==(const ClockSave&) const = default;
};

struct SessionTokenSave {
    std::string playerName;
    std::string token;

    bool operator==(const SessionTokenSave&) const = default;
};

struct SaveData {
    uint32_t version{SAVE_FORMAT_VERSION};
    std::string inviteCode;
    GameMetaSave game;
    ClockSave clock;
    std::vector<PlayerSave> players;
    FarmSave farm;
    CommunityCenterSave community;
    std::vector<GroundItemSave> groundItems;
    std::vector<PlacedObjectSave> placedObjects;
    std::vector<SessionTokenSave> sessionTokens;

    bool operator==(const SaveData&) const = default;
};

#endif  // SAVE_DATA_H

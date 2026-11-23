#include "server/model/community/bundleRewardService.h"

#include <cstdint>
#include <string>

#include "common/config/game_config.h"
#include "common/constants/model/AnimalType.h"
#include "common/constants/model/PointOfInterest.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/items/ItemId.h"
#include "server/model/items/groundItemService.h"
#include "server/model/items/itemFactory.h"
#include "server/model/map/gameMap.h"
#include "server/model/players/playerService.h"

namespace {

constexpr uint8_t CROP_SEED_REWARD_QUANTITY = 5;
constexpr uint32_t METALS_REWARD_GOLD = 500;
constexpr float COMBAT_REWARD_VITAL_BUFF = 0.25f;
// En celdas del mapa.
constexpr float ANIMAL_REWARD_SPACING = 2.0f;
constexpr float ANIMAL_REWARD_Y_OFFSET = 2.0f;
constexpr uint32_t COW_FALLBACK_BUY_PRICE = 80;
constexpr uint32_t CHICKEN_FALLBACK_BUY_PRICE = 20;
constexpr AnimalType ANIMAL_REWARD_ENTRIES[] = {AnimalType::COW, AnimalType::CHICKEN,
                                                AnimalType::CHICKEN};

uint32_t configBuyPrice(const GameConfig& config, const std::string& key, uint32_t fallback) {
    const auto price = config.prices.find(key);
    if (price == config.prices.end() || !price->second.buy_price.has_value()) {
        return fallback;
    }
    return *price->second.buy_price;
}

}  // namespace

BundleRewardService::BundleRewardService(const GameConfig& config, PlayerService& players,
                                         Farm& farm, GameMap& map, GroundItemService& groundItems):
        config(config), players(players), farm(farm), map(map), groundItems(groundItems) {}

void BundleRewardService::giveItemToAll(const ItemStack& stack) {
    players.forEachPlayer([this, &stack](uint16_t, Player& player) {
        if (!player.addItem(stack)) {
            groundItems.drop(stack, player.getMapPosition());
        }
    });
}

void BundleRewardService::giveGoldToAll(uint32_t amount) {
    players.forEachPlayer([amount](uint16_t, Player& player) { player.addGoldenCoins(amount); });
}

void BundleRewardService::giveAnimalReward() {
    // Los animales aparecen en la granja, frente a la puerta de la cabaña.
    const MapPosition house = map.getPoiPosition(PointOfInterest::FARM_HOUSE);
    uint8_t index = 0;
    for (const AnimalType type: ANIMAL_REWARD_ENTRIES) {
        const Position position{
                house.position.x + static_cast<float>(index) * ANIMAL_REWARD_SPACING,
                house.position.y + ANIMAL_REWARD_Y_OFFSET};
        ++index;
        if (farm.addAnimal(type, position)) {
            continue;
        }
        const std::string priceKey = type == AnimalType::COW ? "cow" : "chicken";
        const uint32_t fallback =
                type == AnimalType::COW ? COW_FALLBACK_BUY_PRICE : CHICKEN_FALLBACK_BUY_PRICE;
        giveGoldToAll(configBuyPrice(config, priceKey, fallback));
    }
}

void BundleRewardService::apply(BundleId id) {
    switch (id) {
        case BundleId::CROPS: {
            const ItemId seeds[] = {ItemId::STRAWBERRY_SEED, ItemId::GREEN_ONION_SEED,
                                    ItemId::POTATO_SEED, ItemId::PUMPKIN_SEED};
            for (const ItemId seedId: seeds) {
                const auto seed = ItemFactory::createFromCatalog(static_cast<uint16_t>(seedId));
                if (seed.has_value()) {
                    giveItemToAll(ItemStack{*seed, CROP_SEED_REWARD_QUANTITY});
                }
            }
            return;
        }
        case BundleId::METALS:
            giveGoldToAll(METALS_REWARD_GOLD);
            return;
        case BundleId::ANIMAL_PRODUCTS:
            giveAnimalReward();
            return;
        case BundleId::COMBAT:
            players.forEachPlayer([](uint16_t, Player& player) {
                player.applyPermanentVitalBuff(COMBAT_REWARD_VITAL_BUFF);
            });
            return;
        case BundleId::MONEY:
            // El reward de mercado lo maneja CommunityCenterService.
            return;
    }
}

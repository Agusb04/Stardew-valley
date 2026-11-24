#include "server/model/world/cheatService.h"

#include <algorithm>

#include "common/constants/model/BundleId.h"
#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/MapZone.h"
#include "server/model/community/communityCenterService.h"
#include "server/model/farming/farm.h"
#include "server/model/gameWorld.h"

CheatService::CheatService(GameWorld& world, CommunityCenterService& community, Farm& farm):
        world(world), community(community), farm(farm) {}

void CheatService::apply(uint16_t playerId, CheatCode code, uint8_t bundle, int32_t amount) {
    world.withPlayer(playerId, [&](Player& player) {
        switch (code) {
            case CheatCode::SET_HEALTH:
                player.setHealth(
                        std::clamp(static_cast<float>(amount), 0.0F, player.getMaxHealth()));
                break;
            case CheatCode::SET_ENERGY:
                player.setEnergy(
                        std::clamp(static_cast<float>(amount), 0.0F, player.getMaxEnergy()));
                break;
            case CheatCode::ADD_GOLD:
                if (amount >= 0) {
                    player.addGoldenCoins(static_cast<uint32_t>(amount));
                } else {
                    player.deductGoldenCoins(static_cast<uint32_t>(-static_cast<int64_t>(amount)));
                }
                break;
            case CheatCode::COMPLETE_BUNDLE:
                if (bundle < BUNDLE_COUNT) {
                    const BundleId id = static_cast<BundleId>(bundle);
                    world.handleBundleEvent(id,
                                            community.getCommunityCenter().forceCompleteBundle(id));
                }
                break;
            case CheatCode::COMPLETE_ALL_BUNDLES:
                for (uint8_t i = 0; i < BUNDLE_COUNT; ++i) {
                    const BundleId id = static_cast<BundleId>(i);
                    world.handleBundleEvent(id,
                                            community.getCommunityCenter().forceCompleteBundle(id));
                }
                break;
            case CheatCode::NEXT_DUNGEON_LEVEL: {
                const MapPosition& current = player.getMapPosition();
                if (current.zone != MapZone::DUNGEON || current.dungeonLevel >= DUNGEON_MAX_LEVEL) {
                    break;
                }
                const auto nextLevel = static_cast<uint8_t>(current.dungeonLevel + 1);
                // Aparece frente a la escalera por la que se llega a ese nivel desde este.
                const std::optional<MapPosition> arrival = world.gameMap.arrivalPoint(
                        MapZone::DUNGEON, current.dungeonLevel, MapZone::DUNGEON, nextLevel);
                if (arrival.has_value()) {
                    world.changePlayerZone(playerId, *arrival);
                }
                break;
            }
            case CheatCode::CARE_ALL_CROPS:
                farm.careAllCrops();
                break;
            case CheatCode::CARE_ALL_ANIMALS:
                farm.careAllAnimals();
                break;
        }
    });
}

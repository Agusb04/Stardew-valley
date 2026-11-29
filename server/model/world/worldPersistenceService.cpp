#include "server/model/world/worldPersistenceService.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "common/constants/model/MapZone.h"
#include "server/contracts/persistence/SaveError.h"
#include "server/model/gameWorld.h"
#include "server/model/persistence/ItemConversion.h"

SaveData WorldPersistenceService::capture(const GameWorld& world) {
    SaveData save;
    save.game.gameName = world.gameInfo.gameName;
    save.game.ownerName = world.gameInfo.ownerName;
    save.game.mode = static_cast<uint8_t>(world.mode);
    save.game.maxPlayers = world.gameInfo.maxPlayers == 0 ?
                                   static_cast<uint8_t>(std::min<std::uint16_t>(
                                           world.config.game.max_players, 255)) :
                                   world.gameInfo.maxPlayers;
    save.game.mapId = world.gameInfo.mapId;
    save.game.cheatsEnabled = world.gameInfo.cheatsEnabled;
    save.clock = ClockSave{world.clock.getCurrentDay(), world.clock.getDayTimeSeconds()};

    for (const auto& [id, player]: world.playerService.getPlayers()) {
        save.players.push_back(player.toSave());
    }
    std::sort(save.players.begin(), save.players.end(),
              [](const PlayerSave& a, const PlayerSave& b) { return a.name < b.name; });

    save.farm = world.farm.toSave();
    save.community = world.communityCenterService.getCommunityCenter().toSave();
    save.community.marketRewardPending = world.communityCenterService.isMarketRewardPending();
    save.community.marketRewardActive = world.communityCenterService.isMarketRewardActive();
    save.community.marketRewardDay = world.communityCenterService.getMarketRewardDay();
    for (const GroundItem& ground: world.groundItems.getItems()) {
        save.groundItems.push_back(GroundItemSave{
                ItemConversion::toSave(ground.stack), static_cast<uint8_t>(ground.position.zone),
                ground.position.dungeonLevel, ground.position.position.x,
                ground.position.position.y});
    }
    world.worldObjects.collectPlacedObjects(save.placedObjects);
    return save;
}

void WorldPersistenceService::restore(GameWorld& world, const SaveData& save) {
    if (!world.playerService.getPlayers().empty()) {
        throw std::logic_error("restoreState requiere un mundo sin jugadores");
    }
    if (save.game.mode > static_cast<uint8_t>(GameMode::MULTIPLAYER)) {
        throw SaveError("Guardado inválido: modo de juego desconocido");
    }

    std::vector<GroundItem> restoredGround;
    for (const GroundItemSave& ground: save.groundItems) {
        if (ground.zone > static_cast<uint8_t>(MapZone::ROBIN_SHOP)) {
            throw SaveError("Guardado inválido: ítem del suelo en una zona desconocida");
        }
        restoredGround.push_back(
                GroundItem{ItemConversion::fromSave(ground.item),
                           MapPosition{Position{ground.x, ground.y},
                                       static_cast<MapZone>(ground.zone), ground.dungeonLevel}});
    }

    world.farm.restore(save.farm);
    world.communityCenterService.getCommunityCenter().restore(save.community);
    world.worldObjects.restore(save.placedObjects);

    // IDs provisorios desde arriba del rango: los IDs de cliente crecen desde 1, así que no chocan.
    uint16_t placeholderId = std::numeric_limits<uint16_t>::max();
    const bool repeatedPlayer = std::any_of(
            save.players.begin(), save.players.end(), [&](const PlayerSave& playerSave) {
                return world.playerService.findPlayerByName(playerSave.name).has_value() ||
                       !world.playerService.restorePlayer(placeholderId--, playerSave);
            });
    if (repeatedPlayer) {
        throw SaveError("Guardado inválido: jugador repetido");
    }

    world.groundItems.restore(std::move(restoredGround));
    world.clock.restore(save.clock.day, save.clock.dayTimeSeconds);
    world.npcInteractions.setDay(world.clock.getCurrentDay());
    world.communityCenterService.restoreMarketRewardState(
            save.community.marketRewardPending, save.community.marketRewardActive,
            save.community.marketRewardDay, world.clock.getCurrentDay());

    world.gameInfo.gameName = save.game.gameName;
    world.gameInfo.ownerName = save.game.ownerName;
    // El máximo nunca puede superar el del servidor, aunque el archivo diga otra cosa.
    const auto serverLimit = static_cast<uint8_t>(std::min<std::uint16_t>(
            world.config.game.max_players, std::numeric_limits<uint8_t>::max()));
    world.gameInfo.maxPlayers =
            std::clamp<uint8_t>(save.game.maxPlayers, 1, std::max<uint8_t>(serverLimit, 1));
    world.gameInfo.mapId = save.game.mapId;
    world.gameInfo.cheatsEnabled = save.game.cheatsEnabled;
    world.mode = static_cast<GameMode>(save.game.mode);
    // Una partida cuyo centro comunitario está completo ya terminó: no se reactiva al cargarla.
    world.state = world.communityCenterService.getCommunityCenter().allCompleted() ?
                          GameState::FINISHED :
                          GameState::PAUSED;
}

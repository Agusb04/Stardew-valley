#include "server/infrastructure/persistence/SaveCodec.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

// ------------------------------------------------------------------ escritura

template <typename T>
void put(toml::table& table, const char* key, T value) {
    if constexpr (std::is_same_v<T, bool>) {
        table.insert_or_assign(key, value);
    } else if constexpr (std::is_floating_point_v<T>) {
        table.insert_or_assign(key, static_cast<double>(value));
    } else if constexpr (std::is_integral_v<T>) {
        table.insert_or_assign(key, static_cast<int64_t>(value));
    } else {
        table.insert_or_assign(key, std::move(value));
    }
}

// ------------------------------------------------------------------- lectura

[[noreturn]] void fail(const std::string& context, const std::string& what) {
    throw SaveError("Guardado inválido (" + context + "): " + what);
}

const toml::node& requireNode(const toml::table& table, const char* key,
                              const std::string& context) {
    const toml::node* node = table.get(key);
    if (node == nullptr) {
        fail(context, std::string("falta '") + key + "'");
    }
    return *node;
}

template <typename T>
T requireInt(const toml::table& table, const char* key, const std::string& context) {
    const toml::node& node = requireNode(table, key, context);
    if (!node.is_integer()) {
        fail(context, std::string("'") + key + "' debe ser un entero");
    }
    const int64_t value = node.as_integer()->get();
    if (value < static_cast<int64_t>(std::numeric_limits<T>::min()) ||
        value > static_cast<int64_t>(std::numeric_limits<T>::max())) {
        fail(context, std::string("'") + key + "' fuera de rango");
    }
    return static_cast<T>(value);
}

// Tope de magnitud de cualquier número guardado: lejos de lo que el juego usa, pero lo bastante
// chico como para que convertir una posición a índice de tile (int32) nunca desborde.
constexpr double MAX_ABS_FLOAT = 1.0e9;

float requireFloat(const toml::table& table, const char* key, const std::string& context) {
    const toml::node& node = requireNode(table, key, context);
    double value = 0.0;
    if (node.is_floating_point()) {
        value = node.as_floating_point()->get();
    } else if (node.is_integer()) {
        value = static_cast<double>(node.as_integer()->get());
    } else {
        fail(context, std::string("'") + key + "' debe ser un número");
    }
    // `nan` e `inf` son TOML válido pero romperían la simulación (relojes, posiciones).
    if (!std::isfinite(value) || std::fabs(value) > MAX_ABS_FLOAT) {
        fail(context, std::string("'") + key + "' no es un número finito razonable");
    }
    return static_cast<float>(value);
}

bool requireBool(const toml::table& table, const char* key, const std::string& context) {
    const toml::node& node = requireNode(table, key, context);
    if (!node.is_boolean()) {
        fail(context, std::string("'") + key + "' debe ser un booleano");
    }
    return node.as_boolean()->get();
}

std::string requireString(const toml::table& table, const char* key, const std::string& context) {
    const toml::node& node = requireNode(table, key, context);
    if (!node.is_string()) {
        fail(context, std::string("'") + key + "' debe ser un string");
    }
    return node.as_string()->get();
}

const toml::table& requireTable(const toml::table& table, const char* key,
                                const std::string& context) {
    const toml::node& node = requireNode(table, key, context);
    if (!node.is_table()) {
        fail(context, std::string("'") + key + "' debe ser una tabla");
    }
    return *node.as_table();
}

// Recorre un array de tablas; una ausencia equivale a una lista vacía (el encoder omite las
// listas vacías).
template <typename Fn>
void forEachTable(const toml::table& table, const char* key, const std::string& context, Fn fn) {
    const toml::node* node = table.get(key);
    if (node == nullptr) {
        return;
    }
    if (!node->is_array()) {
        fail(context, std::string("'") + key + "' debe ser una lista");
    }
    for (const toml::node& element: *node->as_array()) {
        if (!element.is_table()) {
            fail(context, std::string("'") + key + "' debe contener tablas");
        }
        fn(*element.as_table());
    }
}

template <typename T, typename Encode>
void putList(toml::table& table, const char* key, const std::vector<T>& items, Encode encode) {
    if (items.empty()) {
        return;
    }
    toml::array array;
    for (const T& item: items) {
        // cppcheck-suppress useStlAlgorithm
        array.push_back(encode(item));
    }
    table.insert_or_assign(key, std::move(array));
}

// ----------------------------------------------------------------- componentes

toml::table encodeItem(const ItemSave& item) {
    toml::table table;
    put(table, "id", item.id);
    put(table, "name", item.name);
    put(table, "type", item.type);
    put(table, "is_tool", item.isTool);
    put(table, "quality", item.quality);
    put(table, "quantity", item.quantity);
    return table;
}

ItemSave decodeItem(const toml::table& table, const std::string& context) {
    ItemSave item;
    item.id = requireInt<uint16_t>(table, "id", context);
    item.name = requireString(table, "name", context);
    item.type = requireInt<uint8_t>(table, "type", context);
    item.isTool = requireBool(table, "is_tool", context);
    item.quality = requireInt<uint8_t>(table, "quality", context);
    item.quantity = requireInt<uint8_t>(table, "quantity", context);
    return item;
}

toml::table encodePlayer(const PlayerSave& player) {
    toml::table table;
    put(table, "name", player.name);
    put(table, "zone", player.zone);
    put(table, "dungeon_level", player.dungeonLevel);
    put(table, "x", player.x);
    put(table, "y", player.y);
    put(table, "max_health", player.maxHealth);
    put(table, "health", player.health);
    put(table, "max_energy", player.maxEnergy);
    put(table, "energy", player.energy);
    put(table, "weapon_damage", player.weaponDamage);
    put(table, "movement_speed", player.movementSpeed);
    put(table, "facing", player.facing);
    put(table, "gold", player.gold);
    put(table, "skin", player.skinIndex);
    put(table, "hair", player.hairIndex);
    put(table, "hair_color", player.hairColorIndex);
    put(table, "shirt", player.shirtIndex);
    put(table, "pants", player.pantsIndex);
    put(table, "hat", player.hatIndex);
    put(table, "accessory", player.accessoryIndex);
    put(table, "selected_slot", player.selectedSlot);
    put(table, "unconscious", player.unconscious);
    put(table, "ready_for_next_day", player.readyForNextDay);
    putList(table, "inventory", player.inventory, [](const InventorySlotSave& slot) {
        toml::table entry = encodeItem(slot.item);
        put(entry, "slot", slot.slot);
        return entry;
    });
    return table;
}

PlayerSave decodePlayer(const toml::table& table) {
    PlayerSave player;
    player.name = requireString(table, "name", "jugador");
    const std::string context = "jugador '" + player.name + "'";
    player.zone = requireInt<uint8_t>(table, "zone", context);
    player.dungeonLevel = requireInt<uint8_t>(table, "dungeon_level", context);
    player.x = requireFloat(table, "x", context);
    player.y = requireFloat(table, "y", context);
    player.maxHealth = requireFloat(table, "max_health", context);
    player.health = requireFloat(table, "health", context);
    player.maxEnergy = requireFloat(table, "max_energy", context);
    player.energy = requireFloat(table, "energy", context);
    player.weaponDamage = requireFloat(table, "weapon_damage", context);
    player.movementSpeed = requireFloat(table, "movement_speed", context);
    player.facing = requireInt<uint8_t>(table, "facing", context);
    player.gold = requireInt<uint32_t>(table, "gold", context);
    player.skinIndex = requireInt<uint8_t>(table, "skin", context);
    player.hairIndex = requireInt<uint8_t>(table, "hair", context);
    // Los guardados anteriores al color de pelo no tienen la clave: default 0.
    player.hairColorIndex = table.get("hair_color") != nullptr ?
                                    requireInt<uint8_t>(table, "hair_color", context) :
                                    0;
    player.shirtIndex = requireInt<uint8_t>(table, "shirt", context);
    player.pantsIndex = requireInt<uint8_t>(table, "pants", context);
    player.hatIndex = requireInt<uint8_t>(table, "hat", context);
    player.accessoryIndex = requireInt<uint8_t>(table, "accessory", context);
    player.selectedSlot = requireInt<uint8_t>(table, "selected_slot", context);
    player.unconscious = requireBool(table, "unconscious", context);
    player.readyForNextDay = requireBool(table, "ready_for_next_day", context);
    forEachTable(table, "inventory", context, [&](const toml::table& entry) {
        InventorySlotSave slot;
        slot.slot = requireInt<uint8_t>(entry, "slot", context);
        slot.item = decodeItem(entry, context);
        player.inventory.push_back(std::move(slot));
    });
    return player;
}

toml::table encodeTile(const TileSave& tile) {
    toml::table table;
    put(table, "x", tile.x);
    put(table, "y", tile.y);
    put(table, "soil", tile.soil);
    if (tile.crop.has_value()) {
        toml::table crop;
        put(crop, "id", tile.crop->id);
        put(crop, "species", tile.crop->species);
        put(crop, "state", tile.crop->state);
        put(crop, "water_today", tile.crop->currentWaterToday);
        put(crop, "growth_days", tile.crop->currentGrowthDays);
        put(crop, "hours_waiting_water", tile.crop->hoursWaitingForWater);
        put(crop, "hours_waiting_harvest", tile.crop->hoursWaitingForHarvest);
        table.insert_or_assign("crop", std::move(crop));
    }
    return table;
}

TileSave decodeTile(const toml::table& table) {
    const std::string context = "tile de granja";
    TileSave tile;
    tile.x = requireFloat(table, "x", context);
    tile.y = requireFloat(table, "y", context);
    tile.soil = requireInt<uint8_t>(table, "soil", context);
    if (table.get("crop") != nullptr) {
        const toml::table& crop = requireTable(table, "crop", context);
        CropSave save;
        save.id = requireInt<uint16_t>(crop, "id", context);
        save.species = requireInt<uint8_t>(crop, "species", context);
        save.state = requireInt<uint8_t>(crop, "state", context);
        save.currentWaterToday = requireInt<uint8_t>(crop, "water_today", context);
        save.currentGrowthDays = requireInt<uint8_t>(crop, "growth_days", context);
        save.hoursWaitingForWater = requireInt<uint16_t>(crop, "hours_waiting_water", context);
        save.hoursWaitingForHarvest = requireInt<uint16_t>(crop, "hours_waiting_harvest", context);
        tile.crop = save;
    }
    return tile;
}

toml::table encodeFarm(const FarmSave& farm) {
    toml::table table;
    put(table, "next_crop_id", farm.nextCropId);
    put(table, "next_animal_id", farm.nextAnimalId);
    put(table, "hour_accumulator_seconds", farm.hourAccumulatorSeconds);
    putList(table, "tiles", farm.tiles, encodeTile);
    putList(table, "animals", farm.animals, [](const AnimalSave& animal) {
        toml::table entry;
        put(entry, "id", animal.id);
        put(entry, "type", animal.type);
        put(entry, "x", animal.x);
        put(entry, "y", animal.y);
        put(entry, "days_since_production", animal.daysSinceLastProduction);
        put(entry, "product_ready", animal.productReady);
        return entry;
    });
    putList(table, "dropped_products", farm.droppedProducts, [](const DroppedProductSave& product) {
        toml::table entry;
        put(entry, "producer", product.producer);
        put(entry, "x", product.x);
        put(entry, "y", product.y);
        put(entry, "quantity", product.quantity);
        return entry;
    });
    return table;
}

FarmSave decodeFarm(const toml::table& table) {
    const std::string context = "granja";
    FarmSave farm;
    farm.nextCropId = requireInt<uint16_t>(table, "next_crop_id", context);
    farm.nextAnimalId = requireInt<uint16_t>(table, "next_animal_id", context);
    farm.hourAccumulatorSeconds = requireFloat(table, "hour_accumulator_seconds", context);
    forEachTable(table, "tiles", context,
                 [&](const toml::table& entry) { farm.tiles.push_back(decodeTile(entry)); });
    forEachTable(table, "animals", context, [&](const toml::table& entry) {
        AnimalSave animal;
        animal.id = requireInt<uint16_t>(entry, "id", context);
        animal.type = requireInt<uint8_t>(entry, "type", context);
        animal.x = requireFloat(entry, "x", context);
        animal.y = requireFloat(entry, "y", context);
        animal.daysSinceLastProduction =
                requireInt<uint8_t>(entry, "days_since_production", context);
        animal.productReady = requireBool(entry, "product_ready", context);
        farm.animals.push_back(animal);
    });
    forEachTable(table, "dropped_products", context, [&](const toml::table& entry) {
        DroppedProductSave product;
        product.producer = requireInt<uint8_t>(entry, "producer", context);
        product.x = requireFloat(entry, "x", context);
        product.y = requireFloat(entry, "y", context);
        product.quantity = requireInt<uint32_t>(entry, "quantity", context);
        farm.droppedProducts.push_back(product);
    });
    return farm;
}

toml::table encodeCommunity(const CommunityCenterSave& community) {
    toml::table table;
    put(table, "skull_survived", community.skullSurvived);
    put(table, "market_reward_pending", community.marketRewardPending);
    put(table, "market_reward_active", community.marketRewardActive);
    put(table, "market_reward_day", community.marketRewardDay);
    putList(table, "bundles", community.bundles, [](const BundleSave& bundle) {
        toml::table entry;
        put(entry, "id", bundle.id);
        put(entry, "completed", bundle.completed);
        put(entry, "progress", bundle.progress);
        toml::array donated;
        for (const uint8_t amount: bundle.donated) {
            // cppcheck-suppress useStlAlgorithm
            donated.push_back(static_cast<int64_t>(amount));
        }
        entry.insert_or_assign("donated", std::move(donated));
        return entry;
    });
    if (!community.skeletonLevels.empty()) {
        toml::array levels;
        for (const uint8_t level: community.skeletonLevels) {
            // cppcheck-suppress useStlAlgorithm
            levels.push_back(static_cast<int64_t>(level));
        }
        table.insert_or_assign("skeleton_levels", std::move(levels));
    }
    putList(table, "vampire_pairs", community.vampirePairs, [](const VampirePairSave& pair) {
        toml::table entry;
        put(entry, "level", pair.level);
        put(entry, "id_a", pair.idA);
        put(entry, "id_b", pair.idB);
        put(entry, "male", pair.male);
        put(entry, "female", pair.female);
        return entry;
    });
    putList(table, "orc_kills", community.orcKills, [](const HordeKillsSave& horde) {
        toml::table entry;
        put(entry, "horde_id", horde.hordeId);
        put(entry, "kills", horde.kills);
        return entry;
    });
    return table;
}

CommunityCenterSave decodeCommunity(const toml::table& table) {
    const std::string context = "centro comunitario";
    CommunityCenterSave community;
    community.skullSurvived = requireBool(table, "skull_survived", context);
    community.marketRewardPending = requireBool(table, "market_reward_pending", context);
    community.marketRewardActive = requireBool(table, "market_reward_active", context);
    community.marketRewardDay = requireInt<uint32_t>(table, "market_reward_day", context);
    forEachTable(table, "bundles", context, [&](const toml::table& entry) {
        BundleSave bundle;
        bundle.id = requireInt<uint8_t>(entry, "id", context);
        bundle.completed = requireBool(entry, "completed", context);
        bundle.progress = requireInt<uint32_t>(entry, "progress", context);
        const toml::node& donated = requireNode(entry, "donated", context);
        if (!donated.is_array()) {
            fail(context, "'donated' debe ser una lista");
        }
        for (const toml::node& amount: *donated.as_array()) {
            const int64_t value = amount.is_integer() ? amount.as_integer()->get() : -1;
            if (value < 0 || value > std::numeric_limits<uint8_t>::max()) {
                fail(context, "'donated' con un valor inválido");
            }
            bundle.donated.push_back(static_cast<uint8_t>(value));
        }
        community.bundles.push_back(std::move(bundle));
    });
    if (const toml::node* levels = table.get("skeleton_levels")) {
        if (!levels->is_array()) {
            fail(context, "'skeleton_levels' debe ser una lista");
        }
        for (const toml::node& level: *levels->as_array()) {
            const int64_t value = level.is_integer() ? level.as_integer()->get() : -1;
            if (value < 0 || value > std::numeric_limits<uint8_t>::max()) {
                fail(context, "'skeleton_levels' con un valor inválido");
            }
            community.skeletonLevels.push_back(static_cast<uint8_t>(value));
        }
    }
    forEachTable(table, "vampire_pairs", context, [&](const toml::table& entry) {
        VampirePairSave pair;
        pair.level = requireInt<uint8_t>(entry, "level", context);
        pair.idA = requireInt<uint16_t>(entry, "id_a", context);
        pair.idB = requireInt<uint16_t>(entry, "id_b", context);
        pair.male = requireBool(entry, "male", context);
        pair.female = requireBool(entry, "female", context);
        community.vampirePairs.push_back(pair);
    });
    forEachTable(table, "orc_kills", context, [&](const toml::table& entry) {
        HordeKillsSave horde;
        horde.hordeId = requireInt<uint16_t>(entry, "horde_id", context);
        horde.kills = requireInt<uint8_t>(entry, "kills", context);
        community.orcKills.push_back(horde);
    });
    return community;
}

}  // namespace

namespace SaveCodec {

toml::table encode(const SaveData& data) {
    toml::table root;
    put(root, "version", data.version);
    put(root, "invite_code", data.inviteCode);

    toml::table game;
    put(game, "name", data.game.gameName);
    put(game, "owner", data.game.ownerName);
    put(game, "mode", data.game.mode);
    put(game, "max_players", data.game.maxPlayers);
    put(game, "map_id", data.game.mapId);
    put(game, "cheats_enabled", data.game.cheatsEnabled);
    root.insert_or_assign("game", std::move(game));

    toml::table clock;
    put(clock, "day", data.clock.day);
    put(clock, "day_time_seconds", data.clock.dayTimeSeconds);
    root.insert_or_assign("clock", std::move(clock));

    putList(root, "players", data.players, encodePlayer);
    root.insert_or_assign("farm", encodeFarm(data.farm));
    root.insert_or_assign("community", encodeCommunity(data.community));
    putList(root, "ground_items", data.groundItems, [](const GroundItemSave& ground) {
        toml::table entry = encodeItem(ground.item);
        put(entry, "zone", ground.zone);
        put(entry, "dungeon_level", ground.dungeonLevel);
        put(entry, "x", ground.x);
        put(entry, "y", ground.y);
        return entry;
    });
    putList(root, "placed_objects", data.placedObjects, [](const PlacedObjectSave& object) {
        toml::table entry;
        put(entry, "id", object.id);
        put(entry, "item_id", object.itemId);
        put(entry, "x", object.x);
        put(entry, "y", object.y);
        put(entry, "zone", object.zone);
        put(entry, "flipped", object.flipped);
        // Solo los cofres llevan inventario; los guardados viejos no tienen la clave.
        putList(entry, "chest_items", object.items, [](const InventorySlotSave& slot) {
            toml::table itemEntry = encodeItem(slot.item);
            put(itemEntry, "slot", slot.slot);
            return itemEntry;
        });
        return entry;
    });
    putList(root, "session_tokens", data.sessionTokens, [](const SessionTokenSave& token) {
        toml::table entry;
        put(entry, "player", token.playerName);
        put(entry, "token", token.token);
        return entry;
    });
    return root;
}

SaveData decode(const toml::table& table) {
    const std::string context = "archivo";
    SaveData data;
    data.version = requireInt<uint32_t>(table, "version", context);
    if (data.version != SAVE_FORMAT_VERSION) {
        fail(context, "versión " + std::to_string(data.version) + " no soportada");
    }
    data.inviteCode = requireString(table, "invite_code", context);

    const toml::table& game = requireTable(table, "game", context);
    data.game.gameName = requireString(game, "name", "partida");
    data.game.ownerName = requireString(game, "owner", "partida");
    data.game.mode = requireInt<uint8_t>(game, "mode", "partida");
    data.game.maxPlayers = requireInt<uint8_t>(game, "max_players", "partida");
    data.game.mapId = requireString(game, "map_id", "partida");
    // Los guardados anteriores no tenían el flag: seguían permitiendo cheats.
    data.game.cheatsEnabled =
            game.contains("cheats_enabled") ? requireBool(game, "cheats_enabled", "partida") : true;

    const toml::table& clock = requireTable(table, "clock", context);
    data.clock.day = requireInt<uint32_t>(clock, "day", "reloj");
    data.clock.dayTimeSeconds = requireFloat(clock, "day_time_seconds", "reloj");

    forEachTable(table, "players", context,
                 [&](const toml::table& entry) { data.players.push_back(decodePlayer(entry)); });
    data.farm = decodeFarm(requireTable(table, "farm", context));
    data.community = decodeCommunity(requireTable(table, "community", context));
    forEachTable(table, "ground_items", context, [&](const toml::table& entry) {
        GroundItemSave ground;
        ground.item = decodeItem(entry, "ítem del suelo");
        ground.zone = requireInt<uint8_t>(entry, "zone", "ítem del suelo");
        ground.dungeonLevel = requireInt<uint8_t>(entry, "dungeon_level", "ítem del suelo");
        ground.x = requireFloat(entry, "x", "ítem del suelo");
        ground.y = requireFloat(entry, "y", "ítem del suelo");
        data.groundItems.push_back(std::move(ground));
    });
    forEachTable(table, "placed_objects", context, [&](const toml::table& entry) {
        PlacedObjectSave object;
        object.id = requireInt<uint16_t>(entry, "id", "objeto colocado");
        object.itemId = requireInt<uint16_t>(entry, "item_id", "objeto colocado");
        object.x = requireFloat(entry, "x", "objeto colocado");
        object.y = requireFloat(entry, "y", "objeto colocado");
        // Los guardados anteriores a la cabaña no tienen la clave: están en la granja (0).
        object.zone = entry.get("zone") != nullptr ?
                              requireInt<uint8_t>(entry, "zone", "objeto colocado") :
                              0;
        object.flipped =
                entry.get("flipped") != nullptr && requireBool(entry, "flipped", "objeto colocado");
        // Los guardados viejos (y las decoraciones) no tienen la clave: inventario vacío.
        forEachTable(entry, "chest_items", "objeto colocado", [&](const toml::table& itemEntry) {
            InventorySlotSave slot;
            slot.slot = requireInt<uint8_t>(itemEntry, "slot", "ítem de cofre");
            slot.item = decodeItem(itemEntry, "ítem de cofre");
            object.items.push_back(std::move(slot));
        });
        data.placedObjects.push_back(std::move(object));
    });
    forEachTable(table, "session_tokens", context, [&](const toml::table& entry) {
        SessionTokenSave token;
        token.playerName = requireString(entry, "player", "token de sesión");
        token.token = requireString(entry, "token", "token de sesión");
        data.sessionTokens.push_back(std::move(token));
    });
    return data;
}

}  // namespace SaveCodec

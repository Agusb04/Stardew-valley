#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "common/map/MapSerializer.h"
#include "common/map/MapValidator.h"
#include "gtest/gtest.h"

namespace {

constexpr int32_t SIZE = 4;
constexpr std::size_t MAX_PLAYERS = 4;

Zone makeZone(MapZone type) {
    Zone zone{};
    zone.type = type;
    zone.name = "zona";
    zone.width = SIZE;
    zone.height = SIZE;
    const auto cellCount = static_cast<std::size_t>(SIZE) * static_cast<std::size_t>(SIZE);
    zone.ground.cells.assign(cellCount, 1);
    zone.objects.cells.assign(cellCount, 0);
    zone.collision.cells.assign(cellCount, 0);
    return zone;
}

Marker marker(MarkerType type, int32_t x, int32_t y) {
    Marker result{};
    result.type = type;
    result.x = x;
    result.y = y;
    return result;
}

Marker link(MarkerType type, int32_t x, int32_t y, MapZone zone, uint8_t level = 0) {
    Marker result = marker(type, x, y);
    result.destination = Destination{zone, level};
    return result;
}

Marker npc(NpcType which, int32_t x, int32_t y) {
    Marker result = marker(MarkerType::NPC, x, y);
    result.npc = which;
    return result;
}

// Un mundo que cumple todas las reglas: la entrada a la mazmorra está en la granja, y cada nivel
// tiene salida a la granja y escaleras al nivel anterior y al siguiente. Todas las puertas y
// escaleras están en la fila de arriba (y = 0): el jugador aparece en la celda de abajo (y = 1).
WorldMap validWorld() {
    WorldMap map{};
    map.name = "Mundo";
    map.farm = makeZone(MapZone::FARM);
    map.cabin = makeZone(MapZone::CABIN);
    map.townMarket = makeZone(MapZone::TOWN_MARKET);
    map.communityCenter = makeZone(MapZone::COMMUNITY_CENTER);

    map.farm.markers = {marker(MarkerType::CABIN, 2, 0),
                        link(MarkerType::DOOR, 0, 0, MapZone::CABIN),
                        link(MarkerType::DOOR, 1, 0, MapZone::TOWN_MARKET),
                        link(MarkerType::DOOR, 3, 0, MapZone::DUNGEON, 1)};
    map.cabin.markers = {link(MarkerType::DOOR, 0, 0, MapZone::FARM), marker(MarkerType::BED, 1, 1),
                         marker(MarkerType::BED, 2, 1), marker(MarkerType::BED, 1, 2),
                         marker(MarkerType::BED, 2, 2)};
    map.townMarket.markers = {link(MarkerType::DOOR, 0, 0, MapZone::FARM),
                              link(MarkerType::DOOR, 1, 0, MapZone::COMMUNITY_CENTER),
                              npc(NpcType::MARNIE, 1, 1),
                              npc(NpcType::CLINT, 2, 1),
                              npc(NpcType::PIERRE, 1, 2),
                              npc(NpcType::ROBIN, 2, 2)};
    map.communityCenter.markers = {link(MarkerType::DOOR, 0, 0, MapZone::TOWN_MARKET)};

    for (uint8_t level = DUNGEON_MIN_LEVEL; level <= DUNGEON_MAX_LEVEL; ++level) {
        Zone zone = makeZone(MapZone::DUNGEON);
        zone.markers.push_back(link(MarkerType::DOOR, 0, 0, MapZone::FARM));
        if (level < DUNGEON_MAX_LEVEL) {
            zone.markers.push_back(link(MarkerType::STAIRS, 1, 0, MapZone::DUNGEON, level + 1));
        }
        if (level > DUNGEON_MIN_LEVEL) {
            zone.markers.push_back(link(MarkerType::STAIRS, 2, 0, MapZone::DUNGEON, level - 1));
        }
        map.dungeon.push_back(zone);
    }
    return map;
}

std::vector<std::string> validate(const WorldMap& map) {
    return MapValidator::validate(map, MAX_PLAYERS);
}

// Alguno de los errores contiene el texto dado.
bool hasError(const std::vector<std::string>& errors, const std::string& text) {
    return std::any_of(errors.begin(), errors.end(), [&](const std::string& error) {
        return error.find(text) != std::string::npos;
    });
}

}  // namespace

TEST(MapValidatorTest, AValidWorldHasNoErrors) {
    const auto errors = validate(validWorld());

    EXPECT_TRUE(errors.empty()) << (errors.empty() ? "" : errors.front());
}

TEST(MapValidatorTest, RequiresExactlyTenDungeonLevels) {
    WorldMap few = validWorld();
    few.dungeon.pop_back();
    EXPECT_TRUE(hasError(validate(few), "10 niveles"));

    WorldMap many = validWorld();
    many.dungeon.push_back(makeZone(MapZone::DUNGEON));
    EXPECT_TRUE(hasError(validate(many), "10 niveles"));
}

TEST(MapValidatorTest, EveryLevelNeedsAnExitDoor) {
    WorldMap map = validWorld();
    map.dungeon[4].markers.erase(map.dungeon[4].markers.begin());  // la puerta de salida del 5

    EXPECT_TRUE(hasError(validate(map), "mazmorra nivel 5"));
    EXPECT_TRUE(hasError(validate(map), "salida"));
}

TEST(MapValidatorTest, LevelsOneToNineNeedWayToTheNextLevel) {
    WorldMap map = validWorld();
    map.dungeon[2].markers.erase(map.dungeon[2].markers.begin() + 1);  // escalera 3 -> 4

    EXPECT_TRUE(hasError(validate(map), "mazmorra nivel 3"));
    EXPECT_TRUE(hasError(validate(map), "siguiente"));
}

TEST(MapValidatorTest, LastLevelDoesNotNeedANextLevel) {
    // validWorld() ya no tiene escalera hacia abajo en el nivel 10 y no da errores.
    EXPECT_TRUE(validate(validWorld()).empty());
}

TEST(MapValidatorTest, AllFourNpcsMustBeInTheMarket) {
    WorldMap map = validWorld();
    map.townMarket.markers.pop_back();  // falta Robin

    EXPECT_TRUE(hasError(validate(map), "ROBIN"));
}

TEST(MapValidatorTest, AnNpcCannotBeRepeated) {
    WorldMap map = validWorld();
    map.townMarket.markers.back() = npc(NpcType::MARNIE, 2, 2);

    const auto errors = validate(map);
    EXPECT_TRUE(hasError(errors, "MARNIE"));
    EXPECT_TRUE(hasError(errors, "ROBIN"));
}

TEST(MapValidatorTest, AnNpcMarkerNeedsAnNpcAndOthersMustNotHaveOne) {
    WorldMap missing = validWorld();
    missing.townMarket.markers.back().npc.reset();
    EXPECT_TRUE(hasError(validate(missing), "npc"));

    WorldMap extra = validWorld();
    extra.cabin.markers[1].npc = NpcType::CLINT;  // una cama con npc
    EXPECT_TRUE(hasError(validate(extra), "npc"));
}

TEST(MapValidatorTest, TheFarmNeedsExactlyOneCabin) {
    WorldMap none = validWorld();
    none.farm.markers.erase(none.farm.markers.begin());
    EXPECT_TRUE(hasError(validate(none), "cabaña"));

    WorldMap two = validWorld();
    two.farm.markers.push_back(marker(MarkerType::CABIN, 3, 0));
    EXPECT_TRUE(hasError(validate(two), "cabaña"));
}

TEST(MapValidatorTest, TheFarmNeedsADoorToTheCabin) {
    WorldMap map = validWorld();
    map.farm.markers.erase(map.farm.markers.begin() + 1);

    EXPECT_TRUE(hasError(validate(map), "puerta a la cabaña"));
}

TEST(MapValidatorTest, TheCabinNeedsOneBedPerPlayer) {
    WorldMap map = validWorld();
    map.cabin.markers.pop_back();

    EXPECT_TRUE(hasError(validate(map), "camas"));
    EXPECT_TRUE(MapValidator::validate(map, 3).empty());  // con 3 jugadores alcanza
}

TEST(MapValidatorTest, TwoBedsCannotShareACell) {
    WorldMap map = validWorld();
    map.cabin.markers.back() = marker(MarkerType::BED, 1, 1);

    EXPECT_TRUE(hasError(validate(map), "misma celda"));
}

TEST(MapValidatorTest, EveryZoneMustBeReachable) {
    WorldMap noCommunity = validWorld();
    noCommunity.townMarket.markers.erase(noCommunity.townMarket.markers.begin() + 1);
    EXPECT_TRUE(hasError(validate(noCommunity), "centro comunitario"));

    WorldMap noDungeon = validWorld();
    noDungeon.farm.markers.pop_back();  // la puerta de la granja a la mazmorra
    EXPECT_TRUE(hasError(validate(noDungeon), "nivel 1"));
}

TEST(MapValidatorTest, TheDungeonIsEnteredAtLevelOne) {
    WorldMap map = validWorld();
    map.farm.markers.back().destination->level = 3;

    EXPECT_TRUE(hasError(validate(map), "nivel 1"));
}

TEST(MapValidatorTest, ADoorMustHaveADestination) {
    WorldMap map = validWorld();
    map.farm.markers[1].destination.reset();

    EXPECT_TRUE(hasError(validate(map), "destino"));
}

TEST(MapValidatorTest, ADestinationMustExist) {
    WorldMap map = validWorld();
    map.dungeon[0].markers[1].destination->level = 11;

    EXPECT_TRUE(hasError(validate(map), "no existe"));
}

TEST(MapValidatorTest, DoorsMustComeBack) {
    WorldMap map = validWorld();
    map.communityCenter.markers.clear();  // el centro comunitario no vuelve al mercado

    EXPECT_TRUE(hasError(validate(map), "no vuelve"));
}

TEST(MapValidatorTest, DungeonExitsComeBackThroughTheEntrance) {
    // Las salidas de los niveles 2 a 10 llegan a la puerta de la granja que entra a la mazmorra.
    // validWorld() lo cumple; sin esa puerta, las salidas no tienen a dónde volver.
    WorldMap map = validWorld();
    map.farm.markers.pop_back();

    EXPECT_TRUE(hasError(validate(map), "no vuelve"));
}

TEST(MapValidatorTest, ArrivalCellMustExist) {
    WorldMap map = validWorld();
    // La puerta que vuelve a la granja queda en la última fila: no existe la celda de abajo.
    map.townMarket.markers[0].y = SIZE - 1;

    EXPECT_TRUE(hasError(validate(map), "celda de llegada"));
}

TEST(MapValidatorTest, ArrivalCellMustBeWalkable) {
    WorldMap map = validWorld();
    map.cabin.collision.cells[map.cabin.index(0, 1)] = 1;  // debajo de la puerta (0, 0)

    EXPECT_TRUE(hasError(validate(map), "celda de llegada"));
}

TEST(MapValidatorTest, CollisionOnlyAllowsZeroAndOne) {
    WorldMap map = validWorld();
    map.farm.collision.cells[5] = 2;

    EXPECT_TRUE(hasError(validate(map), "collision"));
}

TEST(MapValidatorTest, LayersMustMatchTheZoneSize) {
    WorldMap map = validWorld();
    map.farm.ground.cells.pop_back();

    EXPECT_TRUE(hasError(validate(map), "ground"));
}

TEST(MapValidatorTest, MarkersMustBeInsideTheirZone) {
    WorldMap map = validWorld();
    map.farm.markers[0].x = SIZE;

    EXPECT_TRUE(hasError(validate(map), "fuera de la zona"));
}

// Si el validador cambia y el mapa de ejemplo queda viejo, este test avisa.
TEST(MapValidatorTest, TheExampleWorldFileIsValid) {
    const std::filesystem::path path =
            std::filesystem::path(TALLER_SOURCE_DIR) / "common" / "map" / "mundo_ejemplo.toml";

    const WorldMap map = MapSerializer::load(path);
    const auto errors = validate(map);

    EXPECT_EQ(map.dungeon.size(), 10u);
    EXPECT_TRUE(errors.empty()) << (errors.empty() ? "" : errors.front());
}

TEST(MapValidatorTest, ASpriteThatIsNotInTheCatalogIsAnError) {
    WorldMap map = validWorld();
    map.farm.sprites.push_back(PlacedSprite{"sprite_inventado", 1, 1, 1, 1});

    const auto errors = validate(map);

    EXPECT_TRUE(hasError(errors, "sprite_inventado"));
    EXPECT_TRUE(hasError(errors, "'granja'"));
}

TEST(MapValidatorTest, ASpriteInsideTheZoneIsFine) {
    WorldMap map = validWorld();
    map.farm.sprites.push_back(PlacedSprite{"tree_a_1", 0, 0, 2, 3});  // cabe en la zona de 4x4

    EXPECT_TRUE(validate(map).empty());
}

TEST(MapValidatorTest, ASpriteThatSticksOutOfTheZoneIsAnError) {
    WorldMap map = validWorld();
    map.farm.sprites.push_back(
            PlacedSprite{"tree_a_1", 3, 0, 2, 3});  // ocupa x = 3 y 4: la zona llega a 3

    EXPECT_TRUE(hasError(validate(map), "se sale de la zona"));
}

TEST(MapValidatorTest, ASpriteWithAnImpossibleSizeIsAnError) {
    WorldMap map = validWorld();
    map.farm.sprites.push_back(PlacedSprite{"tree_a_1", 0, 0, 0, 3});

    EXPECT_TRUE(hasError(validate(map), "tamaño"));
}

TEST(MapValidatorTest, TheCellBesideTheDoorDoesNotMatter) {
    WorldMap map = validWorld();
    // El jugador aparece debajo de la puerta, no al lado: que la celda de al lado esté bloqueada
    // no es un problema.
    map.cabin.collision.cells[map.cabin.index(1, 0)] = 1;

    EXPECT_TRUE(validate(map).empty());
}

// Los mensajes los lee quien usa el editor, que no necesariamente programa: tienen que nombrar las
// zonas y los marcadores en español, no con los nombres internos del código.
TEST(MapValidatorTest, MessagesUseSpanishNamesForZonesAndMarkers) {
    WorldMap map = validWorld();
    map.farm.markers[1].destination.reset();  // una puerta de la granja sin destino
    map.dungeon[4].markers.erase(map.dungeon[4].markers.begin());  // el nivel 5 sin salida

    const auto errors = validate(map);

    EXPECT_TRUE(hasError(errors, "PUERTA"));
    EXPECT_TRUE(hasError(errors, "'granja'"));
    EXPECT_TRUE(hasError(errors, "'mazmorra nivel 5'"));
    for (const std::string& error: errors) {
        EXPECT_EQ(error.find("DOOR"), std::string::npos) << error;
        EXPECT_EQ(error.find("farm"), std::string::npos) << error;
        EXPECT_EQ(error.find("dungeon"), std::string::npos) << error;
    }
}

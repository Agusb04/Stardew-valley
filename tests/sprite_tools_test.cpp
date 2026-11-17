#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/map/MapData.h"
#include "common/map/SpriteCatalog.h"
#include "editor/controller/MapEditor.h"
#include "editor/controller/SpriteTools.h"
#include "editor/controller/Tools.h"
#include "gtest/gtest.h"

namespace {

constexpr int32_t SIZE = 30;
const ZoneId FARM{MapZone::FARM, 0};

Zone makeZone(MapZone type) {
    Zone zone{};
    zone.type = type;
    zone.width = SIZE;
    zone.height = SIZE;
    const auto cells = static_cast<std::size_t>(SIZE) * SIZE;
    zone.ground.cells.assign(cells, 0);
    zone.objects.cells.assign(cells, 0);
    zone.collision.cells.assign(cells, 0);
    return zone;
}

WorldMap makeWorld() {
    WorldMap map{};
    map.farm = makeZone(MapZone::FARM);
    map.cabin = makeZone(MapZone::CABIN);
    map.townMarket = makeZone(MapZone::TOWN_MARKET);
    map.communityCenter = makeZone(MapZone::COMMUNITY_CENTER);
    map.dungeon.push_back(makeZone(MapZone::DUNGEON));
    return map;
}

bool blocked(const MapEditor& editor, int32_t x, int32_t y) {
    const Zone& zone = editor.map().farm;
    return zone.collision.cells[zone.index(x, y)] != 0;
}

std::size_t blockedCount(const MapEditor& editor) {
    const std::vector<uint16_t>& cells = editor.map().farm.collision.cells;
    return static_cast<std::size_t>(
            std::count_if(cells.begin(), cells.end(), [](uint16_t cell) { return cell != 0; }));
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Colocar
// ---------------------------------------------------------------------------------------------

TEST(SpriteToolsTest, PlacingASpriteAddsItWithItsSizeFromTheCatalog) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");  // 2 x 3 celdas

    // Se apunta a la celda de abajo a la izquierda: (5, 10). La esquina de arriba queda en (5, 8).
    EXPECT_TRUE(editor.use(place, FARM, 5, 10));

    ASSERT_EQ(editor.map().farm.sprites.size(), 1u);
    const PlacedSprite& tree = editor.map().farm.sprites[0];
    EXPECT_EQ(tree.sprite, "tree_a_1");
    EXPECT_EQ(tree.x, 5);
    EXPECT_EQ(tree.y, 8);
    EXPECT_EQ(tree.width, 2);
    EXPECT_EQ(tree.height, 3);
}

TEST(SpriteToolsTest, ASpriteBlocksTheCellsItCovers) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");

    editor.use(place, FARM, 5, 10);

    EXPECT_EQ(blockedCount(editor), 6u);  // 2 x 3
    EXPECT_TRUE(blocked(editor, 5, 8));
    EXPECT_TRUE(blocked(editor, 6, 10));
    EXPECT_FALSE(blocked(editor, 7, 10));
    EXPECT_FALSE(blocked(editor, 5, 7));
}

TEST(SpriteToolsTest, UndoingAPlacementRemovesTheSpriteAndFreesTheCells) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");
    editor.use(place, FARM, 5, 10);

    editor.undo();

    EXPECT_TRUE(editor.map().farm.sprites.empty());
    EXPECT_EQ(blockedCount(editor), 0u);
    EXPECT_FALSE(editor.canUndo());  // fue un solo paso

    editor.redo();
    EXPECT_EQ(editor.map().farm.sprites.size(), 1u);
    EXPECT_EQ(blockedCount(editor), 6u);
}

TEST(SpriteToolsTest, AnInvalidPositionPlacesNothing) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");
    editor.use(place, FARM, 5, 10);

    EXPECT_FALSE(editor.use(place, FARM, 6, 10));   // se superpone con el árbol
    EXPECT_FALSE(editor.use(place, FARM, 0, 1));    // se sale por arriba
    EXPECT_FALSE(editor.use(place, FARM, 29, 10));  // se sale por la derecha
    EXPECT_EQ(editor.map().farm.sprites.size(), 1u);
}

TEST(SpriteToolsTest, AnUnknownSpriteIdPlacesNothing) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("no_existe");

    EXPECT_FALSE(editor.use(place, FARM, 5, 10));
    EXPECT_TRUE(editor.map().farm.sprites.empty());
}

TEST(SpriteToolsTest, PlacingABuildingAlsoPlacesItsDoorAndCabinMarkers) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("cabin_house");  // 5 x 6, puerta en la celda (3, 5) de la huella

    // Abajo a la izquierda en (4, 15): la esquina de arriba queda en (4, 10) y la puerta en (7,
    // 15).
    ASSERT_TRUE(editor.use(place, FARM, 4, 15));

    const Zone& farm = editor.map().farm;
    ASSERT_EQ(farm.sprites.size(), 1u);
    ASSERT_EQ(farm.markers.size(), 2u);
    const Marker& door = farm.markers[0];
    EXPECT_EQ(door.type, MarkerType::DOOR);
    EXPECT_EQ(door.x, 7);
    EXPECT_EQ(door.y, 15);
    ASSERT_TRUE(door.destination.has_value());
    EXPECT_EQ(door.destination->zone, MapZone::CABIN);
    EXPECT_EQ(farm.markers[1].type, MarkerType::CABIN);

    editor.undo();  // todo junto, en un solo paso
    EXPECT_TRUE(editor.map().farm.sprites.empty());
    EXPECT_TRUE(editor.map().farm.markers.empty());
}

TEST(SpriteToolsTest, EachBuildingLeadsToItsOwnZone) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler market("market_store");
    PlaceSpriteHandler center("community_center");

    ASSERT_TRUE(editor.use(market, FARM, 1, 12));
    ASSERT_TRUE(editor.use(center, FARM, 14, 12));

    const Zone& farm = editor.map().farm;
    ASSERT_EQ(farm.markers.size(), 2u);  // las puertas; solo las cabañas agregan el marcador CABIN
    EXPECT_EQ(farm.markers[0].destination->zone, MapZone::TOWN_MARKET);
    EXPECT_EQ(farm.markers[1].destination->zone, MapZone::COMMUNITY_CENTER);
}

TEST(SpriteToolsTest, ABuildingWithoutRoomForItsDoorIsRejected) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("cabin_house");

    // Abajo a la izquierda en (4, 29): ocupa hasta la fila 29 y la celda de enfrente sería la 30.
    EXPECT_FALSE(editor.use(place, FARM, 4, 29));
    EXPECT_TRUE(editor.map().farm.sprites.empty());
}

// ---------------------------------------------------------------------------------------------
// Borrar
// ---------------------------------------------------------------------------------------------

TEST(SpriteToolsTest, RemovingASpriteTakesItOutWhole) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");
    RemoveSpriteHandler remove;
    editor.use(place, FARM, 5, 10);

    // Se puede clickear cualquier celda del sprite, no solo la de abajo a la izquierda.
    EXPECT_TRUE(editor.use(remove, FARM, 6, 8));

    EXPECT_TRUE(editor.map().farm.sprites.empty());
    EXPECT_EQ(blockedCount(editor), 0u);
}

TEST(SpriteToolsTest, UndoingARemovalBringsTheSpriteAndItsCollisionBack) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");
    RemoveSpriteHandler remove;
    editor.use(place, FARM, 5, 10);
    editor.use(remove, FARM, 5, 10);

    editor.undo();

    ASSERT_EQ(editor.map().farm.sprites.size(), 1u);
    EXPECT_EQ(editor.map().farm.sprites[0].x, 5);
    EXPECT_EQ(blockedCount(editor), 6u);
}

TEST(SpriteToolsTest, RemovingWhereThereIsNoSpriteDoesNothing) {
    MapEditor editor(makeWorld());
    RemoveSpriteHandler remove;

    EXPECT_FALSE(editor.use(remove, FARM, 5, 5));
}

TEST(SpriteToolsTest, RemovingABuildingAlsoRemovesItsMarkers) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("cabin_house");
    RemoveSpriteHandler remove;
    editor.use(place, FARM, 4, 15);

    EXPECT_TRUE(editor.use(remove, FARM, 5, 12));

    EXPECT_TRUE(editor.map().farm.sprites.empty());
    EXPECT_TRUE(editor.map().farm.markers.empty());

    editor.undo();
    EXPECT_EQ(editor.map().farm.sprites.size(), 1u);
    EXPECT_EQ(editor.map().farm.markers.size(), 2u);
    EXPECT_EQ(editor.map().farm.markers[0].type, MarkerType::DOOR);  // vuelven en el mismo orden
}

// ---------------------------------------------------------------------------------------------
// Mover
// ---------------------------------------------------------------------------------------------

TEST(SpriteToolsTest, MovingASpriteChangesItsPositionAndItsCollision) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");
    editor.use(place, FARM, 5, 10);
    MoveSpriteHandler move(0);

    ASSERT_TRUE(editor.use(move, FARM, 12, 20));  // la nueva celda de abajo a la izquierda

    const PlacedSprite& tree = editor.map().farm.sprites[0];
    EXPECT_EQ(tree.x, 12);
    EXPECT_EQ(tree.y, 18);
    EXPECT_FALSE(blocked(editor, 5, 10));  // el lugar de antes quedó libre
    EXPECT_TRUE(blocked(editor, 12, 20));
    EXPECT_EQ(blockedCount(editor), 6u);

    editor.undo();
    EXPECT_EQ(editor.map().farm.sprites[0].x, 5);
    EXPECT_TRUE(blocked(editor, 5, 10));
    EXPECT_FALSE(blocked(editor, 12, 20));
}

TEST(SpriteToolsTest, ASpriteCanMoveASingleCellOverItself) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");
    editor.use(place, FARM, 5, 10);
    MoveSpriteHandler move(0);

    EXPECT_TRUE(editor.use(move, FARM, 6, 10));  // el nuevo lugar comparte celdas con el viejo

    EXPECT_EQ(editor.map().farm.sprites[0].x, 6);
    EXPECT_EQ(blockedCount(editor), 6u);
    EXPECT_FALSE(blocked(editor, 5, 10));
    EXPECT_TRUE(blocked(editor, 7, 10));
}

TEST(SpriteToolsTest, MovingToAnInvalidPositionOrTheSameOneDoesNothing) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");
    editor.use(place, FARM, 5, 10);
    editor.use(place, FARM, 12, 10);
    MoveSpriteHandler move(0);

    EXPECT_FALSE(editor.use(move, FARM, 12, 10));  // se superpone con el otro árbol
    EXPECT_FALSE(editor.use(move, FARM, 5, 10));   // es donde ya está
    EXPECT_EQ(editor.map().farm.sprites[0].x, 5);
}

TEST(SpriteToolsTest, MovingABuildingMovesItsMarkersToo) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("cabin_house");
    editor.use(place, FARM, 4, 15);  // esquina de arriba (4, 10), puerta en (7, 15)
    MoveSpriteHandler move(0);

    ASSERT_TRUE(editor.use(move, FARM, 14, 20));  // esquina de arriba (14, 15), puerta en (17, 20)

    const Zone& farm = editor.map().farm;
    ASSERT_EQ(farm.markers.size(), 2u);
    EXPECT_EQ(farm.markers[0].type, MarkerType::DOOR);
    EXPECT_EQ(farm.markers[0].x, 17);
    EXPECT_EQ(farm.markers[0].y, 20);
    EXPECT_EQ(farm.markers[0].destination->zone, MapZone::CABIN);

    editor.undo();
    EXPECT_EQ(editor.map().farm.markers[0].x, 7);
    EXPECT_EQ(editor.map().farm.markers[0].y, 15);
}

TEST(SpriteToolsTest, SpriteIndexAtTellsWhichSpriteIsUnderTheMouse) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("tree_a_1");
    editor.use(place, FARM, 5, 10);
    editor.use(place, FARM, 12, 10);

    EXPECT_EQ(spriteIndexAt(editor.map().farm, 13, 9), std::size_t{1});
    EXPECT_FALSE(spriteIndexAt(editor.map().farm, 9, 9).has_value());
}

// ---------------------------------------------------------------------------------------------
// Puertas, escaleras, camas y comerciantes: sprites que crean su marcador
// ---------------------------------------------------------------------------------------------

TEST(SpriteToolsTest, ADoorSpriteCreatesADoorMarkerWithTheChosenDestination) {
    MapEditor editor(makeWorld());
    // La puerta suelta no sabe a dónde lleva: la ventana le pregunta al usuario y se lo pasa.
    PlaceSpriteHandler place("house_door_panel", Destination{MapZone::TOWN_MARKET, 0});

    // 16 x 23 px: 1 x 2 celdas. Abajo a la izquierda en (5, 10): ocupa (5, 9) y (5, 10).
    ASSERT_TRUE(editor.use(place, FARM, 5, 10));

    ASSERT_EQ(editor.map().farm.sprites.size(), 1u);
    ASSERT_EQ(editor.map().farm.markers.size(), 1u);
    const Marker& door = editor.map().farm.markers[0];
    EXPECT_EQ(door.type, MarkerType::DOOR);
    EXPECT_EQ(door.x, 5);
    EXPECT_EQ(door.y, 10);  // la celda de abajo del dibujo
    ASSERT_TRUE(door.destination.has_value());
    EXPECT_EQ(door.destination->zone, MapZone::TOWN_MARKET);

    editor.undo();  // sprite, colisión y marcador, de una vez
    EXPECT_TRUE(editor.map().farm.sprites.empty());
    EXPECT_TRUE(editor.map().farm.markers.empty());
}

TEST(SpriteToolsTest, ADoorSpriteWithoutADestinationPlacesNothing) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("house_door_panel");  // sin destino

    EXPECT_FALSE(editor.use(place, FARM, 5, 10));
    EXPECT_TRUE(editor.map().farm.sprites.empty());
}

TEST(SpriteToolsTest, ADoorSpriteNeedsRoomInFrontOfIt) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("house_door_panel", Destination{MapZone::FARM, 0});

    EXPECT_FALSE(editor.use(place, FARM, 5, 29));  // la celda de enfrente sería la fila 30
}

TEST(SpriteToolsTest, AStairsSpriteCreatesAStairsMarker) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("dungeon_ladder", Destination{MapZone::DUNGEON, 1});

    ASSERT_TRUE(editor.use(place, FARM, 8, 8));

    ASSERT_EQ(editor.map().farm.markers.size(), 1u);
    EXPECT_EQ(editor.map().farm.markers[0].type, MarkerType::STAIRS);
    EXPECT_EQ(editor.map().farm.markers[0].destination->level, 1);
}

TEST(SpriteToolsTest, ABedSpriteCreatesABedMarkerWithoutAskingAnything) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("bed_single");  // 2 x 3 celdas, no necesita destino ni puerta

    // Abajo a la izquierda en (4, 20): ocupa x = 4..5 e y = 18..20. La cama está en su celda de
    // abajo.
    ASSERT_TRUE(editor.use(place, FARM, 4, 20));

    ASSERT_EQ(editor.map().farm.markers.size(), 1u);
    EXPECT_EQ(editor.map().farm.markers[0].type, MarkerType::BED);
    EXPECT_EQ(editor.map().farm.markers[0].x, 4);
    EXPECT_EQ(editor.map().farm.markers[0].y, 20);
    EXPECT_FALSE(editor.map().farm.markers[0].destination.has_value());
}

TEST(SpriteToolsTest, AMerchantSpriteCreatesItsNpcMarker) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("npc_clint");

    ASSERT_TRUE(editor.use(place, FARM, 10, 10));

    ASSERT_EQ(editor.map().farm.markers.size(), 1u);
    EXPECT_EQ(editor.map().farm.markers[0].type, MarkerType::NPC);
    EXPECT_EQ(editor.map().farm.markers[0].npc, NpcType::CLINT);
}

TEST(SpriteToolsTest, MovingADoorCarriesItsMarkerAndItsDestination) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("house_door_panel", Destination{MapZone::TOWN_MARKET, 0});
    editor.use(place, FARM, 5, 10);
    MoveSpriteHandler move(0);

    ASSERT_TRUE(editor.use(move, FARM, 12, 14));

    ASSERT_EQ(editor.map().farm.markers.size(), 1u);
    EXPECT_EQ(editor.map().farm.markers[0].x, 12);
    EXPECT_EQ(editor.map().farm.markers[0].y, 14);
    EXPECT_EQ(editor.map().farm.markers[0].destination->zone, MapZone::TOWN_MARKET);
}

TEST(SpriteToolsTest, RemovingABedRemovesItsMarker) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("bed_single");
    RemoveSpriteHandler remove;
    editor.use(place, FARM, 4, 20);

    EXPECT_TRUE(editor.use(remove, FARM, 5, 19));

    EXPECT_TRUE(editor.map().farm.markers.empty());
    EXPECT_TRUE(editor.map().farm.sprites.empty());
}

TEST(SpriteToolsTest, ASpriteMarkerIsDrawnByItsSpriteAndALegacyMarkerIsNot) {
    MapEditor editor(makeWorld());
    PlaceSpriteHandler place("bed_single");
    editor.use(place, FARM, 4, 20);
    // Un marcador viejo, puesto sin sprite (como los de los mapas guardados antes).
    Marker legacy{};
    legacy.type = MarkerType::BED;
    legacy.x = 15;
    legacy.y = 15;
    MarkerHandler legacyPlace(legacy);
    editor.use(legacyPlace, FARM, 15, 15);

    const Zone& farm = editor.map().farm;
    EXPECT_TRUE(markerHasSprite(farm, farm.markers[0]));
    EXPECT_FALSE(markerHasSprite(farm, farm.markers[1]));
}

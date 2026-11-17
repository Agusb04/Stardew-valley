#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

#include "common/constants/model/DungeonLimits.h"
#include "editor/controller/MapEditor.h"
#include "editor/controller/Tools.h"
#include "gtest/gtest.h"

namespace {

constexpr int32_t SIZE = 4;
const ZoneId FARM{MapZone::FARM, 0};

Zone makeZone(MapZone type) {
    Zone zone{};
    zone.type = type;
    zone.width = SIZE;
    zone.height = SIZE;
    const auto cells = static_cast<std::size_t>(SIZE) * static_cast<std::size_t>(SIZE);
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

uint16_t groundAt(const MapEditor& editor, int32_t x, int32_t y) {
    const Zone& zone = editor.map().farm;
    return zone.ground.cells[zone.index(x, y)];
}

}  // namespace

TEST(MapEditorTest, PaintChangesOneCell) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);

    EXPECT_TRUE(editor.use(paint, FARM, 1, 2));

    EXPECT_EQ(groundAt(editor, 1, 2), 7);
    EXPECT_EQ(groundAt(editor, 2, 1), 0);
}

TEST(MapEditorTest, PaintingTheSameValueDoesNothing) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 0);  // la celda ya vale 0

    EXPECT_FALSE(editor.use(paint, FARM, 1, 2));
    EXPECT_FALSE(editor.canUndo());
}

TEST(MapEditorTest, PaintOutsideTheZoneDoesNothing) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);

    EXPECT_FALSE(editor.use(paint, FARM, SIZE, 0));
    EXPECT_FALSE(editor.use(paint, FARM, -1, 0));
    EXPECT_FALSE(editor.use(paint, FARM, 0, SIZE));
    EXPECT_FALSE(editor.canUndo());
}

TEST(MapEditorTest, PaintInAZoneThatDoesNotExistDoesNothing) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);

    EXPECT_FALSE(editor.use(paint, ZoneId{MapZone::DUNGEON, 5}, 0, 0));
}

TEST(MapEditorTest, PaintWorksInTheDungeon) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::OBJECTS, 3);

    EXPECT_TRUE(editor.use(paint, ZoneId{MapZone::DUNGEON, 1}, 0, 0));

    EXPECT_EQ(editor.map().dungeon[0].objects.cells[0], 3);
}

TEST(MapEditorTest, EraseSetsTheCellToZero) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::OBJECTS, 9);
    PaintHandler erase(LayerId::OBJECTS, 0);  // borrar es pintar con 0
    editor.use(paint, FARM, 0, 0);

    EXPECT_TRUE(editor.use(erase, FARM, 0, 0));

    EXPECT_EQ(editor.map().farm.objects.cells[0], 0);
}

TEST(MapEditorTest, PaintingTheCollisionLayerBlocksAndFreesACell) {
    MapEditor editor(makeWorld());
    PaintHandler block(LayerId::COLLISION, 1);
    PaintHandler free(LayerId::COLLISION, 0);

    editor.use(block, FARM, 2, 2);
    EXPECT_EQ(editor.map().farm.collision.cells[editor.map().farm.index(2, 2)], 1);

    editor.use(free, FARM, 2, 2);
    EXPECT_EQ(editor.map().farm.collision.cells[editor.map().farm.index(2, 2)], 0);
}

TEST(MapEditorTest, FillReplacesTheConnectedArea) {
    MapEditor editor(makeWorld());
    // Una pared de tiles 5 en la columna x = 2 parte la zona en dos.
    PaintHandler wall(LayerId::GROUND, 5);
    for (int32_t y = 0; y < SIZE; ++y) {
        editor.use(wall, FARM, 2, y);
    }
    FillHandler fill(LayerId::GROUND, 8);

    EXPECT_TRUE(editor.use(fill, FARM, 0, 0));

    EXPECT_EQ(groundAt(editor, 0, 0), 8);
    EXPECT_EQ(groundAt(editor, 1, 3), 8);
    EXPECT_EQ(groundAt(editor, 2, 0), 5);  // la pared queda igual
    EXPECT_EQ(groundAt(editor, 3, 0), 0);  // el otro lado no se toca
}

TEST(MapEditorTest, FillWithTheSameValueDoesNothing) {
    MapEditor editor(makeWorld());
    FillHandler fill(LayerId::GROUND, 0);

    EXPECT_FALSE(editor.use(fill, FARM, 0, 0));
}

TEST(MapEditorTest, FillIsASingleUndoStep) {
    MapEditor editor(makeWorld());
    FillHandler fill(LayerId::GROUND, 4);
    editor.use(fill, FARM, 0, 0);

    editor.undo();

    for (int32_t y = 0; y < SIZE; ++y) {
        for (int32_t x = 0; x < SIZE; ++x) {
            EXPECT_EQ(groundAt(editor, x, y), 0);
        }
    }
    EXPECT_FALSE(editor.canUndo());
}

TEST(MapEditorTest, UndoAndRedoRestoreTheCell) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);
    editor.use(paint, FARM, 1, 1);

    EXPECT_TRUE(editor.canUndo());
    EXPECT_FALSE(editor.canRedo());

    editor.undo();
    EXPECT_EQ(groundAt(editor, 1, 1), 0);
    EXPECT_TRUE(editor.canRedo());

    editor.redo();
    EXPECT_EQ(groundAt(editor, 1, 1), 7);
}

TEST(MapEditorTest, UndoGoesBackStepByStep) {
    MapEditor editor(makeWorld());
    PaintHandler one(LayerId::GROUND, 1);
    PaintHandler two(LayerId::GROUND, 2);
    editor.use(one, FARM, 0, 0);
    editor.use(two, FARM, 0, 0);

    editor.undo();
    EXPECT_EQ(groundAt(editor, 0, 0), 1);
    editor.undo();
    EXPECT_EQ(groundAt(editor, 0, 0), 0);
}

TEST(MapEditorTest, ANewChangeDropsTheRedoHistory) {
    MapEditor editor(makeWorld());
    PaintHandler one(LayerId::GROUND, 1);
    PaintHandler two(LayerId::GROUND, 2);
    editor.use(one, FARM, 0, 0);
    editor.undo();

    editor.use(two, FARM, 1, 0);

    EXPECT_FALSE(editor.canRedo());
}

TEST(MapEditorTest, UndoAndRedoWithNothingToDoAreHarmless) {
    MapEditor editor(makeWorld());

    EXPECT_FALSE(editor.undo().has_value());
    EXPECT_FALSE(editor.redo().has_value());
}

TEST(MapEditorTest, UndoAndRedoTellWhichZoneChanged) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);
    editor.use(paint, ZoneId{MapZone::DUNGEON, 1}, 0, 0);

    const std::optional<ZoneId> undone = editor.undo();
    ASSERT_TRUE(undone.has_value());
    EXPECT_EQ(undone->zone, MapZone::DUNGEON);
    EXPECT_EQ(undone->level, 1);

    const std::optional<ZoneId> redone = editor.redo();
    ASSERT_TRUE(redone.has_value());
    EXPECT_EQ(redone->zone, MapZone::DUNGEON);
}

TEST(MapEditorTest, AStrokeIsASingleUndoStep) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);

    editor.beginStroke();
    editor.use(paint, FARM, 0, 0);
    editor.use(paint, FARM, 1, 0);
    editor.use(paint, FARM, 2, 0);
    // Los cambios de la pasada se ven enseguida, sin esperar al final.
    EXPECT_EQ(groundAt(editor, 2, 0), 7);
    editor.endStroke();

    editor.undo();
    EXPECT_EQ(groundAt(editor, 0, 0), 0);
    EXPECT_EQ(groundAt(editor, 1, 0), 0);
    EXPECT_EQ(groundAt(editor, 2, 0), 0);
    EXPECT_FALSE(editor.canUndo());  // era un solo paso

    editor.redo();
    EXPECT_EQ(groundAt(editor, 0, 0), 7);
    EXPECT_EQ(groundAt(editor, 2, 0), 7);
}

TEST(MapEditorTest, AStrokeThatChangesNothingLeavesNoHistory) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 0);  // las celdas ya valen 0

    editor.beginStroke();
    editor.use(paint, FARM, 0, 0);
    editor.endStroke();

    EXPECT_FALSE(editor.canUndo());
}

TEST(MapEditorTest, AStrokeWithOneChangeUndoesThatChange) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);

    editor.beginStroke();
    editor.use(paint, FARM, 1, 1);
    editor.endStroke();

    const std::optional<ZoneId> undone = editor.undo();
    ASSERT_TRUE(undone.has_value());
    EXPECT_EQ(undone->zone, MapZone::FARM);
    EXPECT_EQ(groundAt(editor, 1, 1), 0);
}

TEST(MapEditorTest, PaintingTheSameCellTwiceInAStrokeUndoesCleanly) {
    MapEditor editor(makeWorld());
    PaintHandler one(LayerId::GROUND, 1);
    PaintHandler two(LayerId::GROUND, 2);

    editor.beginStroke();
    editor.use(one, FARM, 0, 0);
    editor.use(two, FARM, 0, 0);  // la misma celda cambia dos veces dentro de la pasada
    editor.endStroke();

    editor.undo();
    EXPECT_EQ(groundAt(editor, 0, 0), 0);  // vuelve al valor original, no a 1
}

TEST(MapEditorTest, AStrokeCanBeFollowedByOtherChanges) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);
    editor.beginStroke();
    editor.use(paint, FARM, 0, 0);
    editor.use(paint, FARM, 1, 0);
    editor.endStroke();
    PaintHandler other(LayerId::GROUND, 9);
    editor.use(other, FARM, 3, 3);

    editor.undo();  // deshace solo lo último
    EXPECT_EQ(groundAt(editor, 3, 3), 0);
    EXPECT_EQ(groundAt(editor, 0, 0), 7);
    editor.undo();  // y recién ahí la pasada entera
    EXPECT_EQ(groundAt(editor, 0, 0), 0);
}

TEST(MapEditorTest, ANewEditorHasNoUnsavedChanges) {
    MapEditor editor(makeWorld());

    EXPECT_FALSE(editor.isModified());
}

TEST(MapEditorTest, ChangingTheMapMarksItAsModified) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);

    editor.use(paint, FARM, 0, 0);

    EXPECT_TRUE(editor.isModified());
}

TEST(MapEditorTest, SavingClearsTheModifiedMark) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);
    editor.use(paint, FARM, 0, 0);

    editor.markSaved();

    EXPECT_FALSE(editor.isModified());
}

TEST(MapEditorTest, UndoingAfterSavingMakesItModifiedAndRedoingMakesItCleanAgain) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);
    editor.use(paint, FARM, 0, 0);
    editor.markSaved();

    editor.undo();
    EXPECT_TRUE(editor.isModified());  // el archivo tiene el cambio y el mapa ya no

    editor.redo();
    EXPECT_FALSE(editor.isModified());  // volvió a ser igual al archivo
}

TEST(MapEditorTest, UndoingBackToTheSavedStateIsNotModified) {
    MapEditor editor(makeWorld());
    PaintHandler one(LayerId::GROUND, 1);
    PaintHandler two(LayerId::GROUND, 2);
    editor.use(one, FARM, 0, 0);
    editor.markSaved();
    editor.use(two, FARM, 1, 0);
    EXPECT_TRUE(editor.isModified());

    editor.undo();

    EXPECT_FALSE(editor.isModified());
}

TEST(MapEditorTest, ANewChangeAfterUndoingPastTheSavedStateStaysModified) {
    MapEditor editor(makeWorld());
    PaintHandler one(LayerId::GROUND, 1);
    PaintHandler two(LayerId::GROUND, 2);
    editor.use(one, FARM, 0, 0);
    editor.markSaved();
    editor.undo();  // ahora el mapa es anterior a lo guardado

    editor.use(two, FARM, 1, 0);  // un cambio distinto: el estado guardado ya no se puede recuperar
    EXPECT_TRUE(editor.isModified());

    editor.undo();
    EXPECT_TRUE(editor.isModified());  // vuelve al principio, que tampoco es lo que se guardó
}

TEST(MapEditorTest, AStrokeCountsAsOneChangeForTheModifiedMark) {
    MapEditor editor(makeWorld());
    PaintHandler paint(LayerId::GROUND, 7);
    editor.beginStroke();
    editor.use(paint, FARM, 0, 0);
    editor.use(paint, FARM, 1, 0);
    editor.endStroke();
    editor.markSaved();

    editor.undo();
    EXPECT_TRUE(editor.isModified());
    editor.redo();
    EXPECT_FALSE(editor.isModified());
}

TEST(MapEditorTest, MarkerToolPlacesAMarker) {
    MapEditor editor(makeWorld());
    Marker bed{};
    bed.type = MarkerType::BED;
    MarkerHandler place(bed);

    EXPECT_TRUE(editor.use(place, ZoneId{MapZone::CABIN, 0}, 1, 2));

    ASSERT_EQ(editor.map().cabin.markers.size(), 1u);
    EXPECT_EQ(editor.map().cabin.markers[0].type, MarkerType::BED);
    EXPECT_EQ(editor.map().cabin.markers[0].x, 1);
    EXPECT_EQ(editor.map().cabin.markers[0].y, 2);
}

TEST(MapEditorTest, MarkerKeepsItsDestinationAndNpc) {
    MapEditor editor(makeWorld());
    Marker door{};
    door.type = MarkerType::DOOR;
    door.destination = Destination{MapZone::TOWN_MARKET, 0};
    Marker clint{};
    clint.type = MarkerType::NPC;
    clint.npc = NpcType::CLINT;

    MarkerHandler placeDoor(door);
    MarkerHandler placeNpc(clint);
    editor.use(placeDoor, FARM, 0, 0);
    editor.use(placeNpc, FARM, 1, 1);

    ASSERT_EQ(editor.map().farm.markers.size(), 2u);
    EXPECT_EQ(editor.map().farm.markers[0].destination->zone, MapZone::TOWN_MARKET);
    EXPECT_EQ(editor.map().farm.markers[1].npc, NpcType::CLINT);
}

TEST(MapEditorTest, CannotPlaceTwoMarkersInTheSameCell) {
    MapEditor editor(makeWorld());
    Marker bed{};
    bed.type = MarkerType::BED;
    MarkerHandler place(bed);
    editor.use(place, FARM, 1, 1);

    EXPECT_FALSE(editor.use(place, FARM, 1, 1));
    EXPECT_EQ(editor.map().farm.markers.size(), 1u);
}

TEST(MapEditorTest, MarkerOutsideTheZoneIsRejected) {
    MapEditor editor(makeWorld());
    Marker bed{};
    bed.type = MarkerType::BED;
    MarkerHandler place(bed);

    EXPECT_FALSE(editor.use(place, FARM, SIZE, 0));
}

TEST(MapEditorTest, RemoveMarkerTakesItOutAndUndoPutsItBackInPlace) {
    MapEditor editor(makeWorld());
    Marker bed{};
    bed.type = MarkerType::BED;
    MarkerHandler place(bed);
    editor.use(place, FARM, 0, 0);
    editor.use(place, FARM, 1, 0);
    editor.use(place, FARM, 2, 0);
    RemoveMarkerHandler remove;

    EXPECT_TRUE(editor.use(remove, FARM, 1, 0));
    ASSERT_EQ(editor.map().farm.markers.size(), 2u);
    EXPECT_EQ(editor.map().farm.markers[1].x, 2);

    editor.undo();
    ASSERT_EQ(editor.map().farm.markers.size(), 3u);
    EXPECT_EQ(editor.map().farm.markers[1].x, 1);  // vuelve a la misma posición de la lista
}

TEST(MapEditorTest, RemoveMarkerWhereThereIsNoneDoesNothing) {
    MapEditor editor(makeWorld());
    RemoveMarkerHandler remove;

    EXPECT_FALSE(editor.use(remove, FARM, 0, 0));
}

TEST(MapEditorTest, UndoOfAMarkerPlacementRemovesIt) {
    MapEditor editor(makeWorld());
    Marker bed{};
    bed.type = MarkerType::BED;
    MarkerHandler place(bed);
    editor.use(place, FARM, 0, 0);

    editor.undo();
    EXPECT_TRUE(editor.map().farm.markers.empty());

    editor.redo();
    EXPECT_EQ(editor.map().farm.markers.size(), 1u);
}

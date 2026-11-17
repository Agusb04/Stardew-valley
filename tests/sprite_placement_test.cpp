#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "common/map/MapData.h"
#include "common/map/SpriteCatalog.h"
#include "common/map/SpritePlacement.h"
#include "gtest/gtest.h"

namespace {

// Una zona de 20 x 20 celdas, toda libre salvo el borde, que está bloqueado.
Zone makeZone() {
    Zone zone{};
    zone.type = MapZone::FARM;
    zone.width = 20;
    zone.height = 20;
    const auto cells = static_cast<std::size_t>(20) * 20;
    zone.ground.cells.assign(cells, 0);
    zone.objects.cells.assign(cells, 0);
    zone.collision.cells.assign(cells, 0);
    for (int32_t i = 0; i < 20; ++i) {
        zone.collision.cells[zone.index(i, 0)] = 1;
        zone.collision.cells[zone.index(i, 19)] = 1;
        zone.collision.cells[zone.index(0, i)] = 1;
        zone.collision.cells[zone.index(19, i)] = 1;
    }
    return zone;
}

const SpriteDefinition& tree() { return *findSprite("tree_a_1"); }      // 2 x 3 celdas, sin puerta
const SpriteDefinition& cabin() { return *findSprite("cabin_house"); }  // 5 x 6, puerta en (3, 5)

}  // namespace

TEST(SpritePlacementTest, ASpriteInFreeSpaceCanBePlaced) {
    EXPECT_FALSE(placementProblem(makeZone(), tree(), 5, 5, std::nullopt).has_value());
}

TEST(SpritePlacementTest, TheFootprintComesFromTheBottomLeftCell) {
    // Apuntar a la celda (5, 8) con un árbol de 2 x 3 deja su esquina de arriba en (5, 6).
    const SpriteFootprint footprint = footprintFromBottomLeft(tree(), 5, 8);

    EXPECT_EQ(footprint.left, 5);
    EXPECT_EQ(footprint.top, 6);
}

TEST(SpritePlacementTest, ASpriteOutsideTheZoneIsRejected) {
    const Zone zone = makeZone();

    EXPECT_TRUE(placementProblem(zone, tree(), -1, 5, std::nullopt).has_value());
    EXPECT_TRUE(placementProblem(zone, tree(), 5, -1, std::nullopt).has_value());
    EXPECT_TRUE(placementProblem(zone, tree(), 19, 5, std::nullopt)
                        .has_value());  // se sale por la derecha
    EXPECT_TRUE(
            placementProblem(zone, tree(), 5, 18, std::nullopt).has_value());  // se sale por abajo
}

TEST(SpritePlacementTest, TheMessageSaysWhyItIsInvalid) {
    const Zone zone = makeZone();

    const auto problem = placementProblem(zone, tree(), -1, 5, std::nullopt);

    ASSERT_TRUE(problem.has_value());
    EXPECT_NE(problem->find("sale de la zona"), std::string::npos);
}

TEST(SpritePlacementTest, ASpriteOnTheBlockedBorderIsRejected) {
    // El borde de la zona (fila 0) está bloqueado: un árbol de 2 x 3 con la esquina de arriba en
    // (5, 0) lo pisa.
    const auto problem = placementProblem(makeZone(), tree(), 5, 0, std::nullopt);

    ASSERT_TRUE(problem.has_value());
    EXPECT_NE(problem->find("bloqueada"), std::string::npos);
}

TEST(SpritePlacementTest, ASpriteOnABlockedCellIsRejected) {
    Zone zone = makeZone();
    zone.collision.cells[zone.index(6, 7)] = 1;  // una celda del medio del lugar donde iría

    const auto problem = placementProblem(zone, tree(), 5, 6, std::nullopt);

    ASSERT_TRUE(problem.has_value());
    EXPECT_NE(problem->find("bloqueada"), std::string::npos);
}

TEST(SpritePlacementTest, ASpriteOverlappingAnotherIsRejected) {
    Zone zone = makeZone();
    zone.sprites.push_back(PlacedSprite{"tree_a_1", 5, 5, 2, 3});

    const auto problem =
            placementProblem(zone, tree(), 6, 6, std::nullopt);  // se pisan en una celda

    ASSERT_TRUE(problem.has_value());
    EXPECT_NE(problem->find("superpone"), std::string::npos);
}

TEST(SpritePlacementTest, SpritesNextToEachOtherAreFine) {
    Zone zone = makeZone();
    zone.sprites.push_back(PlacedSprite{"tree_a_1", 5, 5, 2, 3});

    EXPECT_FALSE(placementProblem(zone, tree(), 7, 5, std::nullopt).has_value());  // justo al lado
    EXPECT_FALSE(placementProblem(zone, tree(), 5, 8, std::nullopt).has_value());  // justo abajo
}

TEST(SpritePlacementTest, AMovingSpriteDoesNotCollideWithItself) {
    // Al mover un sprite, su propio lugar de antes no cuenta ni como superposición ni como
    // bloqueado (el sprite bloquea las celdas que ocupa).
    Zone zone = makeZone();
    zone.sprites.push_back(PlacedSprite{"tree_a_1", 5, 5, 2, 3});
    for (int32_t y = 5; y < 8; ++y) {
        for (int32_t x = 5; x < 7; ++x) {
            zone.collision.cells[zone.index(x, y)] = 1;
        }
    }

    EXPECT_TRUE(placementProblem(zone, tree(), 5, 5, std::nullopt)
                        .has_value());  // sobre sí mismo, como nuevo
    EXPECT_FALSE(
            placementProblem(zone, tree(), 6, 5, std::size_t{0}).has_value());  // corrido una celda
}

TEST(SpritePlacementTest, ABuildingNeedsFreeSpaceInFrontOfItsDoor) {
    Zone zone = makeZone();

    // La cabaña ocupa 5 x 6 y su puerta está en la celda (3, 5) de la huella. Con la esquina de
    // arriba en (4, 4): la puerta queda en (7, 9) y la celda de enfrente es la (7, 10).
    EXPECT_FALSE(placementProblem(zone, cabin(), 4, 4, std::nullopt).has_value());

    zone.collision.cells[zone.index(7, 10)] = 1;  // se bloquea la celda de enfrente
    const auto blocked = placementProblem(zone, cabin(), 4, 4, std::nullopt);
    ASSERT_TRUE(blocked.has_value());
    EXPECT_NE(blocked->find("puerta"), std::string::npos);
}

TEST(SpritePlacementTest, ABuildingAtTheBottomEdgeHasNoRoomForItsDoor) {
    const Zone zone = makeZone();

    // Esquina de arriba en (4, 13): ocupa hasta la fila 18, y la celda de enfrente de la puerta
    // es la (7, 19), que es el borde bloqueado.
    const auto problem = placementProblem(zone, cabin(), 4, 13, std::nullopt);

    ASSERT_TRUE(problem.has_value());
    EXPECT_NE(problem->find("puerta"), std::string::npos);
}

TEST(SpritePlacementTest, AnotherSpriteCoveringTheDoorFrontIsRejected) {
    Zone zone = makeZone();
    zone.sprites.push_back(PlacedSprite{"tree_a_1", 7, 10, 2, 3});  // tapa la celda (7, 10)

    const auto problem = placementProblem(zone, cabin(), 4, 4, std::nullopt);

    ASSERT_TRUE(problem.has_value());
    EXPECT_NE(problem->find("puerta"), std::string::npos);
}

TEST(SpritePlacementTest, SpriteIndexAtFindsTheSpriteUnderACell) {
    Zone zone = makeZone();
    zone.sprites.push_back(PlacedSprite{"tree_a_1", 5, 5, 2, 3});
    zone.sprites.push_back(PlacedSprite{"tree_a_2", 10, 5, 2, 3});

    EXPECT_EQ(spriteIndexAt(zone, 6, 7), std::size_t{0});
    EXPECT_EQ(spriteIndexAt(zone, 10, 5), std::size_t{1});
    EXPECT_FALSE(spriteIndexAt(zone, 8, 5).has_value());
    EXPECT_FALSE(spriteIndexAt(zone, 5, 8).has_value());  // justo debajo del primero
}

TEST(SpritePlacementTest, TwoSpritesOverlapOnlyIfTheyShareACell) {
    const PlacedSprite a{"x", 5, 5, 2, 3};

    EXPECT_TRUE(spritesOverlap(a, PlacedSprite{"x", 6, 7, 2, 2}));
    EXPECT_FALSE(spritesOverlap(a, PlacedSprite{"x", 7, 5, 2, 3}));
    EXPECT_FALSE(spritesOverlap(a, PlacedSprite{"x", 5, 8, 2, 3}));
    EXPECT_TRUE(spritesOverlap(a, a));
}

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "common/map/MapSerializer.h"
#include "gtest/gtest.h"

namespace {

// Archivo temporal que se borra solo al terminar el test (misma idea que config_loader_test).
class TemporaryToml {
public:
    TemporaryToml(const std::string& name, const std::string& contents):
            path(std::filesystem::temp_directory_path() / name) {
        std::ofstream file(path);
        if (!file.is_open()) {
            throw std::runtime_error("No se pudo crear el archivo temporal");
        }
        file << contents;
    }

    ~TemporaryToml() {
        std::error_code error;
        std::filesystem::remove(path, error);
    }

    const std::filesystem::path& get_path() const { return path; }

private:
    std::filesystem::path path;
};

// Un mundo chico y válido: zonas de 2x2, una puerta con destino, una cama sin destino y dos
// niveles de mazmorra unidos por escaleras.
std::string validToml() {
    return R"toml(
name = "Mundo de prueba"

[farm]
name = "Granja"
width = 2
height = 2
ground = [1, 2, 3, 4]
objects = [0, 0, 5, 0]
collision = [0, 0, 1, 0]

[[farm.markers]]
type = "DOOR"
x = 0
y = 1
destination = { zone = "CABIN", level = 0 }

[[farm.markers]]
type = "CABIN"
x = 1
y = 0

[cabin]
name = "Cabaña"
width = 2
height = 2
ground = [1, 1, 1, 1]
objects = [0, 0, 0, 0]
collision = [0, 0, 0, 0]

[[cabin.markers]]
type = "BED"
x = 0
y = 0

[townMarket]
name = "Mercado"
width = 2
height = 2
ground = [1, 1, 1, 1]
objects = [0, 0, 0, 0]
collision = [0, 0, 0, 0]

[[townMarket.markers]]
type = "NPC"
npc = "MARNIE"
x = 1
y = 1

[communityCenter]
name = "Centro comunitario"
width = 2
height = 2
ground = [1, 1, 1, 1]
objects = [0, 0, 0, 0]
collision = [0, 0, 0, 0]

[[dungeon]]
name = "Mazmorra nivel 1"
width = 2
height = 2
ground = [1, 1, 1, 1]
objects = [0, 0, 0, 0]
collision = [0, 0, 0, 0]

[[dungeon.markers]]
type = "STAIRS"
x = 0
y = 0
destination = { zone = "DUNGEON", level = 2 }

[[dungeon]]
name = "Mazmorra nivel 2"
width = 2
height = 2
ground = [1, 1, 1, 1]
objects = [0, 0, 0, 0]
collision = [0, 0, 0, 0]

[[dungeon.markers]]
type = "STAIRS"
x = 1
y = 0
destination = { zone = "DUNGEON", level = 1 }
)toml";
}

// Devuelve validToml() con la primera aparición de "from" cambiada por "to". Sirve para armar
// archivos rotos a partir del válido.
std::string brokenToml(const std::string& from, const std::string& to) {
    std::string text = validToml();
    const std::size_t position = text.find(from);
    if (position == std::string::npos) {
        throw std::runtime_error("El texto a reemplazar no está en el TOML de prueba: " + from);
    }
    text.replace(position, from.size(), to);
    return text;
}

void expectSameZone(const Zone& expected, const Zone& actual) {
    EXPECT_EQ(expected.name, actual.name);
    EXPECT_EQ(expected.type, actual.type);
    EXPECT_EQ(expected.width, actual.width);
    EXPECT_EQ(expected.height, actual.height);
    EXPECT_EQ(expected.ground.cells, actual.ground.cells);
    EXPECT_EQ(expected.objects.cells, actual.objects.cells);
    EXPECT_EQ(expected.collision.cells, actual.collision.cells);

    ASSERT_EQ(expected.markers.size(), actual.markers.size());
    for (std::size_t i = 0; i < expected.markers.size(); ++i) {
        const Marker& a = expected.markers[i];
        const Marker& b = actual.markers[i];
        EXPECT_EQ(a.type, b.type);
        EXPECT_EQ(a.x, b.x);
        EXPECT_EQ(a.y, b.y);
        EXPECT_EQ(a.npc, b.npc);
        ASSERT_EQ(a.destination.has_value(), b.destination.has_value());
        if (a.destination.has_value()) {
            EXPECT_EQ(a.destination->zone, b.destination->zone);
            EXPECT_EQ(a.destination->level, b.destination->level);
        }
    }
}

}  // namespace

TEST(MapSerializerTest, LoadsAValidMap) {
    const TemporaryToml file("map_serializer_valid.toml", validToml());

    const WorldMap map = MapSerializer::load(file.get_path());

    EXPECT_EQ(map.name, "Mundo de prueba");
    EXPECT_EQ(map.farm.type, MapZone::FARM);
    EXPECT_EQ(map.farm.name, "Granja");
    EXPECT_EQ(map.farm.width, 2);
    EXPECT_EQ(map.farm.height, 2);
    EXPECT_EQ(map.farm.ground.cells, (std::vector<std::uint16_t>{1, 2, 3, 4}));
    EXPECT_EQ(map.farm.collision.cells[map.farm.index(0, 1)], 1);  // celda (x=0, y=1)

    EXPECT_EQ(map.cabin.type, MapZone::CABIN);
    EXPECT_EQ(map.townMarket.type, MapZone::TOWN_MARKET);
    EXPECT_EQ(map.communityCenter.type, MapZone::COMMUNITY_CENTER);

    ASSERT_EQ(map.dungeon.size(), 2u);
    EXPECT_EQ(map.dungeon[0].type, MapZone::DUNGEON);
    EXPECT_EQ(map.dungeon[1].name, "Mazmorra nivel 2");
}

TEST(MapSerializerTest, ReadsMarkerDestinationOnlyWhenPresent) {
    const TemporaryToml file("map_serializer_markers.toml", validToml());

    const WorldMap map = MapSerializer::load(file.get_path());

    ASSERT_EQ(map.farm.markers.size(), 2u);
    EXPECT_EQ(map.farm.markers[0].type, MarkerType::DOOR);
    ASSERT_TRUE(map.farm.markers[0].destination.has_value());
    EXPECT_EQ(map.farm.markers[0].destination->zone, MapZone::CABIN);
    EXPECT_EQ(map.farm.markers[0].destination->level, 0);

    EXPECT_EQ(map.farm.markers[1].type, MarkerType::CABIN);
    EXPECT_FALSE(map.farm.markers[1].destination.has_value());

    EXPECT_EQ(map.dungeon[0].markers[0].destination->level, 2);
}

TEST(MapSerializerTest, SaveThenLoadGivesTheSameMap) {
    const TemporaryToml original("map_serializer_roundtrip_in.toml", validToml());
    const TemporaryToml saved("map_serializer_roundtrip_out.toml", "");

    const WorldMap first = MapSerializer::load(original.get_path());
    MapSerializer::save(first, saved.get_path());
    const WorldMap second = MapSerializer::load(saved.get_path());

    EXPECT_EQ(first.name, second.name);
    expectSameZone(first.farm, second.farm);
    expectSameZone(first.cabin, second.cabin);
    expectSameZone(first.townMarket, second.townMarket);
    expectSameZone(first.communityCenter, second.communityCenter);
    ASSERT_EQ(first.dungeon.size(), second.dungeon.size());
    for (std::size_t i = 0; i < first.dungeon.size(); ++i) {
        expectSameZone(first.dungeon[i], second.dungeon[i]);
    }
}

TEST(MapSerializerTest, FailsWhenTheFileDoesNotExist) {
    const std::filesystem::path missing =
            std::filesystem::temp_directory_path() / "map_serializer_no_existe.toml";

    EXPECT_THROW(MapSerializer::load(missing), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenALayerHasTheWrongSize) {
    // La granja mide 2x2 (4 celdas) y la lista de ground pasa a tener 3.
    const TemporaryToml file("map_serializer_bad_size.toml",
                             brokenToml("ground = [1, 2, 3, 4]", "ground = [1, 2, 3]"));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenACellIsNegative) {
    const TemporaryToml file("map_serializer_negative_cell.toml",
                             brokenToml("ground = [1, 2, 3, 4]", "ground = [1, 2, -3, 4]"));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenACellIsNotAnInteger) {
    const TemporaryToml file("map_serializer_text_cell.toml",
                             brokenToml("ground = [1, 2, 3, 4]", "ground = [1, 2, \"x\", 4]"));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWithAnUnknownMarkerType) {
    const TemporaryToml file("map_serializer_bad_marker.toml",
                             brokenToml("type = \"BED\"", "type = \"BANANA\""));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWithAnUnknownDestinationZone) {
    const TemporaryToml file("map_serializer_bad_zone.toml",
                             brokenToml("zone = \"CABIN\"", "zone = \"LUNA\""));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenTheDestinationIsMissingItsLevel) {
    const TemporaryToml file("map_serializer_half_destination.toml",
                             brokenToml("destination = { zone = \"CABIN\", level = 0 }",
                                        "destination = { zone = \"CABIN\" }"));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenAZoneTableIsMissing) {
    const TemporaryToml file("map_serializer_no_cabin.toml", brokenToml("[cabin]", "[cabina]"));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, TheExampleWorldSurvivesSavingAndLoadingAgain) {
    const std::filesystem::path source =
            std::filesystem::path(TALLER_SOURCE_DIR) / "common" / "map" / "mundo_ejemplo.toml";
    const WorldMap original = MapSerializer::load(source);
    const TemporaryToml savedCopy("map_serializer_example_copy.toml", "");

    MapSerializer::save(original, savedCopy.get_path());
    const WorldMap reloaded = MapSerializer::load(savedCopy.get_path());

    EXPECT_EQ(reloaded.name, original.name);
    expectSameZone(original.farm, reloaded.farm);
    expectSameZone(original.cabin, reloaded.cabin);
    expectSameZone(original.townMarket, reloaded.townMarket);
    expectSameZone(original.communityCenter, reloaded.communityCenter);
    ASSERT_EQ(original.dungeon.size(), reloaded.dungeon.size());
    for (std::size_t i = 0; i < original.dungeon.size(); ++i) {
        expectSameZone(original.dungeon[i], reloaded.dungeon[i]);
    }
}

// El TOML válido de prueba con una lista de sprites agregada a la granja.
std::string tomlWithSprites() {
    return brokenToml("[cabin]\nname", R"toml([[farm.sprites]]
sprite = "tree_a_1"
x = 0
y = 0
width = 2
height = 3

[[farm.sprites]]
sprite = "lamp_red"
x = 1
y = 1
width = 1
height = 2

[cabin]
name)toml");
}

TEST(MapSerializerTest, AMapWithoutSpritesStillLoads) {
    // Los mapas guardados antes de que existieran los sprites no tienen la lista.
    const TemporaryToml file("map_serializer_no_sprites.toml", validToml());

    const WorldMap map = MapSerializer::load(file.get_path());

    EXPECT_TRUE(map.farm.sprites.empty());
    EXPECT_TRUE(map.dungeon[0].sprites.empty());
}

TEST(MapSerializerTest, ReadsThePlacedSprites) {
    const TemporaryToml file("map_serializer_sprites.toml", tomlWithSprites());

    const WorldMap map = MapSerializer::load(file.get_path());

    ASSERT_EQ(map.farm.sprites.size(), 2u);
    EXPECT_EQ(map.farm.sprites[0].sprite, "tree_a_1");
    EXPECT_EQ(map.farm.sprites[0].x, 0);
    EXPECT_EQ(map.farm.sprites[0].y, 0);
    EXPECT_EQ(map.farm.sprites[0].width, 2);
    EXPECT_EQ(map.farm.sprites[0].height, 3);
    EXPECT_EQ(map.farm.sprites[1].sprite, "lamp_red");
    EXPECT_EQ(map.farm.sprites[1].x, 1);
}

TEST(MapSerializerTest, SavedSpritesComeBackTheSame) {
    const TemporaryToml original("map_serializer_sprites_in.toml", tomlWithSprites());
    const TemporaryToml saved("map_serializer_sprites_out.toml", "");

    const WorldMap first = MapSerializer::load(original.get_path());
    MapSerializer::save(first, saved.get_path());
    const WorldMap second = MapSerializer::load(saved.get_path());

    ASSERT_EQ(second.farm.sprites.size(), 2u);
    for (std::size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(second.farm.sprites[i].sprite, first.farm.sprites[i].sprite);
        EXPECT_EQ(second.farm.sprites[i].x, first.farm.sprites[i].x);
        EXPECT_EQ(second.farm.sprites[i].y, first.farm.sprites[i].y);
        EXPECT_EQ(second.farm.sprites[i].width, first.farm.sprites[i].width);
        EXPECT_EQ(second.farm.sprites[i].height, first.farm.sprites[i].height);
    }
}

TEST(MapSerializerTest, FailsWhenASpriteHasNoId) {
    const TemporaryToml file(
            "map_serializer_sprite_no_id.toml",
            tomlWithSprites().replace(tomlWithSprites().find("sprite = \"tree_a_1\"\n"),
                                      std::string("sprite = \"tree_a_1\"\n").size(), ""));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenASpriteHasANegativePosition) {
    std::string text = tomlWithSprites();
    text.replace(text.find("x = 0"), 5, "x = -1");
    const TemporaryToml file("map_serializer_sprite_negative.toml", text);

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenASpriteHasZeroSize) {
    std::string text = tomlWithSprites();
    text.replace(text.find("width = 2"), 9, "width = 0");
    const TemporaryToml file("map_serializer_sprite_zero_size.toml", text);

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenTheSpriteListIsNotAList) {
    const TemporaryToml file(
            "map_serializer_sprites_not_list.toml",
            brokenToml("[cabin]\nname", "[farm.sprites]\nsprite = \"x\"\n\n[cabin]\nname"));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenTheFileIsNotValidToml) {
    const TemporaryToml file("map_serializer_not_toml.toml", "name = [esto no es toml");

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, ReadsTheNpcOfAnNpcMarker) {
    const TemporaryToml file("map_serializer_npc.toml", validToml());

    const WorldMap map = MapSerializer::load(file.get_path());

    ASSERT_EQ(map.townMarket.markers.size(), 1u);
    EXPECT_EQ(map.townMarket.markers[0].type, MarkerType::NPC);
    ASSERT_TRUE(map.townMarket.markers[0].npc.has_value());
    EXPECT_EQ(*map.townMarket.markers[0].npc, NpcType::MARNIE);
    EXPECT_FALSE(map.farm.markers[0].npc.has_value());
}

TEST(MapSerializerTest, ReadsEveryNpcType) {
    const std::vector<std::pair<std::string, NpcType>> cases = {{"MARNIE", NpcType::MARNIE},
                                                                {"CLINT", NpcType::CLINT},
                                                                {"PIERRE", NpcType::PIERRE},
                                                                {"ROBIN", NpcType::ROBIN}};
    for (const auto& [text, expected]: cases) {
        const TemporaryToml file("map_serializer_npc_each.toml",
                                 brokenToml("npc = \"MARNIE\"", "npc = \"" + text + "\""));
        const WorldMap map = MapSerializer::load(file.get_path());
        EXPECT_EQ(*map.townMarket.markers[0].npc, expected) << text;
    }
}

TEST(MapSerializerTest, FailsWhenAnNpcMarkerHasNoNpc) {
    const TemporaryToml file("map_serializer_npc_missing.toml",
                             brokenToml("npc = \"MARNIE\"\n", ""));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWithAnUnknownNpc) {
    const TemporaryToml file("map_serializer_npc_unknown.toml",
                             brokenToml("npc = \"MARNIE\"", "npc = \"SHANE\""));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

TEST(MapSerializerTest, FailsWhenANonNpcMarkerHasAnNpc) {
    const TemporaryToml file("map_serializer_npc_on_bed.toml",
                             brokenToml("type = \"BED\"", "type = \"BED\"\nnpc = \"CLINT\""));

    EXPECT_THROW(MapSerializer::load(file.get_path()), std::runtime_error);
}

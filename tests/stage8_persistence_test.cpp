#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/lobby/CreateGameResult.h"
#include "common/constants/lobby/GameInfo.h"
#include "common/constants/lobby/GameResultCode.h"
#include "gtest/gtest.h"
#include "server/lobby/Lobby.h"
#include "server/persistence/saveFormat.h"
#include "server/persistence/saveManager.h"
#include "tests/test_config.h"

namespace {

class TemporarySaveDirectory {
private:
    std::filesystem::path path;

public:
    TemporarySaveDirectory() {
        static std::atomic<std::uint64_t> counter{0};
        path = std::filesystem::temp_directory_path() /
               ("tpg_stage8_saves_" + std::to_string(counter.fetch_add(1)));
        std::filesystem::remove_all(path);
        std::filesystem::create_directories(path);
    }

    ~TemporarySaveDirectory() { std::filesystem::remove_all(path); }

    const std::filesystem::path& get() const { return path; }
};

SavedGameMetadata sampleMetadata(std::uint16_t id = 7) {
    SavedGameMetadata metadata;
    metadata.info.id = id;
    metadata.info.gameName = "Granja de prueba";
    metadata.info.ownerName = "alice";
    metadata.info.isMultiplayer = true;
    metadata.info.maxPlayers = 4;
    metadata.info.currentPlayers = 2;
    metadata.info.mapId = "forest";
    metadata.inviteCode = "ABC234";
    metadata.dayNumber = 3;
    return metadata;
}

}  // namespace

TEST(SaveManagerTest, InitializesVersionedMultiFileLayout) {
    TemporarySaveDirectory directory;
    SaveManager manager(directory.get());
    const SavedGameMetadata metadata = sampleMetadata();

    manager.initializeSave(metadata);

    const std::filesystem::path gameDirectory = directory.get() / "game_7";
    const std::filesystem::path mainFile = gameDirectory / SaveFormat::MAIN_FILE;
    ASSERT_TRUE(std::filesystem::is_regular_file(mainFile));

    for (const auto& component: SaveFormat::COMPONENT_FILES) {
        EXPECT_TRUE(std::filesystem::is_regular_file(gameDirectory / component.fileName));
    }

    const std::optional<SavedGameMetadata> loaded = manager.loadMetadata(7);
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->info.id, 7);
    EXPECT_EQ(loaded->info.gameName, "Granja de prueba");
    EXPECT_EQ(loaded->info.ownerName, "alice");
    EXPECT_EQ(loaded->dayNumber, 3u);

    std::ifstream input(mainFile);
    const std::string contents((std::istreambuf_iterator<char>(input)),
                               std::istreambuf_iterator<char>());
    EXPECT_NE(contents.find("file \"players\" \"players.save\""), std::string::npos);
}

TEST(SaveManagerTest, RewriteMainFileReplacesTheWholePreviousFile) {
    TemporarySaveDirectory directory;
    SaveManager manager(directory.get());
    SavedGameMetadata metadata = sampleMetadata();
    manager.initializeSave(metadata);

    const std::filesystem::path mainFile = directory.get() / "game_7" / SaveFormat::MAIN_FILE;
    {
        std::ofstream append(mainFile, std::ios::app);
        append << "\nstale_marker true\n";
    }

    metadata.info.gameName = "Partida actualizada";
    metadata.dayNumber = 8;
    manager.rewriteMainFile(metadata);

    std::ifstream input(mainFile);
    const std::string contents((std::istreambuf_iterator<char>(input)),
                               std::istreambuf_iterator<char>());
    EXPECT_EQ(contents.find("stale_marker"), std::string::npos);

    const std::optional<SavedGameMetadata> loaded = manager.loadMetadata(7);
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->info.gameName, "Partida actualizada");
    EXPECT_EQ(loaded->dayNumber, 8u);
}

TEST(LobbyPersistenceTest, ListsSavedGameWithoutAnActiveCreatorOrGameLoop) {
    TemporarySaveDirectory directory;
    SaveManager manager(directory.get());
    manager.initializeSave(sampleMetadata());

    const GameConfig config = makeTestConfig();
    Lobby lobby(config, false, directory.get());
    const std::vector<GameInfo> games = lobby.getListGames();

    ASSERT_EQ(games.size(), 1u);
    EXPECT_EQ(games.front().id, 7);
    EXPECT_EQ(games.front().gameName, "Granja de prueba");
    EXPECT_EQ(games.front().ownerName, "alice");
    EXPECT_TRUE(games.front().isMultiplayer);
    EXPECT_EQ(games.front().mapId, "forest");
    EXPECT_EQ(games.front().currentPlayers, 0);
}

TEST(LobbyPersistenceTest, KeepsSavedIdsReservedWhenCreatingANewGame) {
    TemporarySaveDirectory directory;
    SaveManager manager(directory.get());
    manager.initializeSave(sampleMetadata());

    const GameConfig config = makeTestConfig();
    Lobby lobby(config, false, directory.get());
    const CreateGameResult created = lobby.createGame(20, "bob", "Nueva granja", 2);

    ASSERT_EQ(created.code, GameResultCode::OK);
    EXPECT_GT(created.gameId, 7);
}

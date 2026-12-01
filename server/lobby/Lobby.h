#ifndef LOBBY_H
#define LOBBY_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/lobby/GameInfo.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/constants/model/CharacterAppearance.h"
#include "server/gameLoop.h"
#include "server/lobby/CreateGameResult.h"
#include "server/lobby/JoinGameResult.h"
#include "server/model/map/worldMapCatalog.h"
#include "server/network/NetworkLimits.h"

struct LobbyLimits {
    std::size_t maxGames{NetworkLimits::MAX_GAMES};
};

class ISaveStore;

class Lobby {
private:
    mutable std::mutex lobbyMtx;
    std::unordered_map<uint16_t, std::shared_ptr<GameLoop>> games;
    std::unordered_map<uint16_t, uint16_t> playerGames;
    std::unordered_map<std::string, uint16_t> gamesByInviteCode;
    uint16_t nextId{1};
    const GameConfig& config;
    bool autoStartGameLoops;
    LobbyLimits limits;
    ISaveStore* store;           // nullptr = sin persistencia; no es dueño
    WorldMapCatalog mapCatalog;  

public:
    explicit Lobby(const GameConfig& config, bool autoStartGameLoops = false,
                   LobbyLimits limits = LobbyLimits{}, ISaveStore* store = nullptr);
    ~Lobby();

    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;
    Lobby(Lobby&&) = delete;
    Lobby& operator=(Lobby&&) = delete;

    void disconnectPlayer(uint16_t clientId);

private:
    bool leaveGame(uint16_t clientId);
    void unloadIfEmpty(const std::shared_ptr<GameLoop>& game);
    std::string generateInviteCode();
    std::optional<uint16_t> allocateGameId();
    static std::string normalizeInviteCode(std::string code);
    GameResultCode loadSavedGame(const std::string& inviteCode);

public:
    CreateGameResult createGame(uint16_t playerId, const std::string& playerName,
                                const std::string& gameName, uint8_t maxPlayers,
                                const CharacterAppearance& appearance = {},
                                const std::string& mapId = "default", bool cheatsEnabled = true);

    JoinGameResult joinGame(const std::string& inviteCode, uint16_t playerId,
                            const std::string& playerName, const std::string& sessionToken = {},
                            const CharacterAppearance& appearance = {});

    GameResultCode convertToMultiplayer(uint16_t clientId, uint8_t maxPlayers);

    GameResultCode quitGame(uint16_t clientId);

    std::vector<SavedGameInfo> getSavedGames() const;

    std::shared_ptr<GameLoop> getGameLoop(uint16_t gameId);

    void saveAll();

    void stopAll();
};

#endif

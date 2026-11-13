#ifndef LOBBY_H
#define LOBBY_H

#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/lobby/CreateGameResult.h"
#include "common/constants/lobby/GameInfo.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/constants/lobby/JoinGameResult.h"
#include "common/constants/model/CharacterAppearance.h"
#include "server/gameLoop.h"

class SaveManager;

class Lobby {
private:
    mutable std::mutex lobbyMtx;
    std::unordered_map<uint16_t, std::shared_ptr<GameLoop>> games;
    std::unordered_map<uint16_t, uint16_t> playerGames;
    std::unordered_map<std::string, uint16_t> gamesByInviteCode;
    std::unordered_set<std::string> reservedInviteCodes;
    uint16_t nextId{1};
    const GameConfig& config;
    bool autoStartGameLoops;
    std::unique_ptr<SaveManager> saveManager;

public:
    explicit Lobby(const GameConfig& config, bool autoStartGameLoops = false,
                   std::filesystem::path saveRoot = {});
    ~Lobby();

    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;
    Lobby(Lobby&&) = delete;
    Lobby& operator=(Lobby&&) = delete;

    void removePlayer(uint16_t clientId);
    void disconnectPlayer(uint16_t clientId);

private:
    bool leaveGame(uint16_t clientId);
    std::string generateInviteCode();
    static std::string normalizeInviteCode(std::string code);

public:
    CreateGameResult createGame(uint16_t playerId, const std::string& playerName,
                                const std::string& gameName, uint8_t maxPlayers,
                                const CharacterAppearance& appearance = {},
                                const std::string& mapId = "default");

    // Se une a la partida identificada por su código de invitación (no distingue mayúsculas).
    // Para reconectarse a un jugador desconectado hay que presentar su sessionToken.
    JoinGameResult joinGame(const std::string& inviteCode, uint16_t playerId,
                            const std::string& playerName, const std::string& sessionToken = {},
                            const CharacterAppearance& appearance = {});

    // El dueño de la partida la pasa a modo multijugador.
    GameResultCode convertToMultiplayer(uint16_t clientId);

    // El jugador abandona su partida (conserva su estado: puede volver con su token de sesión) y
    // queda libre para crear o unirse a otra.
    GameResultCode quitGame(uint16_t clientId);

    std::vector<GameInfo> getListGames() const;

    std::shared_ptr<GameLoop> getGameLoop(uint16_t gameId);
    std::shared_ptr<GameLoop> getGameForPlayer(uint16_t clientId);

    void stopAll();
};

#endif

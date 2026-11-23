#ifndef LOBBY_H
#define LOBBY_H

#include <cstddef>
#include <cstdint>
#include <functional>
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

// Límites de recursos del lobby. Los valores por defecto salen de NetworkLimits; los tests los
// reducen para ejercitarlos.
struct LobbyLimits {
    // Tope de partidas simultáneas (incluye las que esperan reconexión).
    std::size_t maxGames{NetworkLimits::MAX_GAMES};
};

class SaveStore;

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
    SaveStore* store;                               // nullptr = sin persistencia; no es dueño
    WorldMapCatalog mapCatalog;                     // mundos jugables, compartidos entre partidas
    std::function<std::string()> inviteCodeSource;  // vacío = aleatorio (solo tests lo cambian)

public:
    // Con un `store`, las partidas se guardan al cerrar el día y con saveAll(), y un JOIN_GAME con
    // el código de una partida guardada (que no está en memoria) la carga desde el disco.
    explicit Lobby(const GameConfig& config, bool autoStartGameLoops = false,
                   LobbyLimits limits = LobbyLimits{}, SaveStore* store = nullptr);
    ~Lobby();

    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;
    Lobby(Lobby&&) = delete;
    Lobby& operator=(Lobby&&) = delete;

    void removePlayer(uint16_t clientId);
    void disconnectPlayer(uint16_t clientId);

private:
    bool leaveGame(uint16_t clientId);
    void unloadIfEmpty(const std::shared_ptr<GameLoop>& game);
    std::string generateInviteCode();
    // Devuelve un ID libre o std::nullopt si se alcanzó el tope de partidas. No repite IDs vivos
    // aunque nextId dé la vuelta. Debe llamarse con lobbyMtx tomado.
    std::optional<uint16_t> allocateGameId();
    static std::string normalizeInviteCode(std::string code);
    // Carga la partida guardada con ese código y la registra. OK si la cargó; INVALID_INVITE_CODE
    // si no hay guardado; GAME_NOT_FOUND si el archivo es ilegible (no se modifica);
    // GAME_CREATION_FAILED si se alcanzó el tope de partidas. Debe llamarse con lobbyMtx tomado.
    GameResultCode loadSavedGame(const std::string& inviteCode);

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

    // Solo para tests: reemplaza el sorteo aleatorio de códigos de invitación.
    void setInviteCodeSource(std::function<std::string()> source);

    // Guarda todas las partidas en memoria (al apagar el servidor). No hace nada sin store.
    void saveAll();

    void stopAll();
};

#endif

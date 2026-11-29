#include "Lobby.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "server/contracts/persistence/ISaveStore.h"
#include "server/gameMode.h"
#include "server/lobby/InviteCodeFormat.h"

Lobby::Lobby(const GameConfig& config, bool autoStartGameLoops, LobbyLimits limits,
             ISaveStore* store):
        config(config),
        autoStartGameLoops(autoStartGameLoops),
        limits(limits),
        store(store),
        mapCatalog(config.maps, config.game.max_players) {
    // Los IDs son de 16 bits y 0 no es válido: nunca puede haber más de 65535 partidas vivas.
    this->limits.maxGames =
            std::min<std::size_t>(this->limits.maxGames, std::numeric_limits<uint16_t>::max() - 1);
}

Lobby::~Lobby() { stopAll(); }

std::string Lobby::normalizeInviteCode(std::string code) {
    std::transform(code.begin(), code.end(), code.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return code;
}

// Debe llamarse con lobbyMtx tomado.
std::string Lobby::generateInviteCode() {
    // Entropía del sistema en cada código: un mt19937 sembrado una vez permitiría predecir los
    // códigos siguientes a partir de los ya vistos.
    std::random_device entropy;
    std::uniform_int_distribution<std::size_t> pick(0, InviteCodeFormat::ALPHABET.size() - 1);
    std::string code;
    do {
        // `inviteCodeSource` es un seam de tests y cppcheck no ve sus asignaciones desde otros
        // translation units. La condición es intencional.
        // cppcheck-suppress knownConditionTrueFalse
        if (inviteCodeSource) {
            code = inviteCodeSource();
            continue;
        }
        code.clear();
        for (std::size_t i = 0; i < InviteCodeFormat::LENGTH; ++i) {
            code.push_back(InviteCodeFormat::ALPHABET[pick(entropy)]);
        }
        // Tampoco se reutiliza el código de una partida guardada que no está cargada: su primer
        // guardado pisaría el archivo viejo.
    } while (gamesByInviteCode.count(code) != 0 || (store != nullptr && store->exists(code)));
    return code;
}

std::optional<uint16_t> Lobby::allocateGameId() {
    if (games.size() >= limits.maxGames) {
        return std::nullopt;
    }
    // maxGames < 65535, así que siempre hay un ID libre y el bucle termina.
    for (;;) {
        const uint16_t candidate = nextId;
        nextId = (nextId == std::numeric_limits<uint16_t>::max()) ? 1 : nextId + 1;
        if (games.find(candidate) == games.end()) {
            return candidate;
        }
    }
}

void Lobby::setInviteCodeSource(std::function<std::string()> source) {
    std::lock_guard<std::mutex> lock(lobbyMtx);
    inviteCodeSource = std::move(source);
}

void Lobby::saveAll() {
    if (store == nullptr) {
        return;
    }
    // Se copian los punteros bajo el lock y se guarda afuera: guardar toca el disco.
    std::vector<std::shared_ptr<GameLoop>> toSave;
    {
        std::lock_guard<std::mutex> lock(lobbyMtx);
        for (const auto& entry: games) {
            const auto& loop = entry.second;
            if (loop) {
                toSave.push_back(loop);
            }
        }
    }
    for (const auto& loop: toSave) {
        loop->saveNow();  // si falla, ya lo logueó: se sigue con las demás
    }
}

GameResultCode Lobby::loadSavedGame(const std::string& inviteCode) {
    if (store == nullptr || !store->exists(inviteCode)) {
        return GameResultCode::INVALID_INVITE_CODE;
    }

    std::optional<SaveData> saved;
    try {
        saved = store->load(inviteCode);
    } catch (const std::exception& error) {
        std::cerr << "No se pudo cargar la partida " << inviteCode << ": " << error.what()
                  << std::endl;
        return GameResultCode::GAME_NOT_FOUND;
    }
    if (!saved.has_value()) {
        return GameResultCode::INVALID_INVITE_CODE;
    }

    const std::optional<uint16_t> id = allocateGameId();
    if (!id.has_value()) {
        return GameResultCode::GAME_CREATION_FAILED;
    }

    // La partida se vuelve a jugar en el mundo con el que se creó (el guardado recuerda su mapId).
    std::shared_ptr<const WorldMap> world;
    try {
        world = mapCatalog.get(saved->game.mapId);
    } catch (const MapLoadError& error) {
        std::cerr << "Partida " << inviteCode << ": " << error.what() << std::endl;
        return GameResultCode::INVALID_MAP;
    }

    GameInfo info;
    info.id = *id;
    info.gameName = saved->game.gameName;
    info.ownerName = saved->game.ownerName;
    info.mapId = mapCatalog.resolveId(saved->game.mapId);
    auto loop = std::make_shared<GameLoop>(config, info, world);
    try {
        loop->restoreFromSave(*saved);
    } catch (const std::exception& error) {
        std::cerr << "Partida " << inviteCode << " inválida: " << error.what() << std::endl;
        return GameResultCode::GAME_NOT_FOUND;
    }

    loop->enablePersistence(store, inviteCode);
    games.emplace(*id, loop);
    gamesByInviteCode.emplace(inviteCode, *id);
    return GameResultCode::OK;
}

void Lobby::stopAll() {
    std::vector<std::shared_ptr<GameLoop>> gamesToStop;
    {
        std::lock_guard<std::mutex> lock(lobbyMtx);
        gamesToStop.reserve(games.size());
        for (const auto& entry: games) {
            const auto& loop = entry.second;
            if (loop) {
                gamesToStop.push_back(loop);
            }
        }
    }

    for (const auto& loop: gamesToStop) {
        loop->stopAndJoin();
    }
}

void Lobby::removePlayer(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);
    playerGames.erase(clientId);
}

void Lobby::disconnectPlayer(uint16_t clientId) { leaveGame(clientId); }

// Con persistencia, una partida sin jugadores conectados se guarda y sale de memoria (se vuelve a
// cargar con JOIN_GAME). Así no ocupa un lugar del tope ni un hilo. Si no se pudo guardar se
// conserva: descargarla perdería el progreso.
void Lobby::unloadIfEmpty(const std::shared_ptr<GameLoop>& game) {
    if (store == nullptr || game->hasConnectedPlayers() || !game->saveNow()) {
        return;
    }
    std::lock_guard<std::mutex> lock(lobbyMtx);
    // Se vuelve a mirar con el lock: alguien pudo reconectarse mientras se guardaba (joinGame
    // trabaja bajo este mismo lock).
    if (game->hasConnectedPlayers()) {
        return;
    }
    const auto it = std::find_if(games.begin(), games.end(),
                                 [&game](const auto& entry) { return entry.second == game; });
    if (it == games.end()) {
        return;
    }
    for (auto codeIt = gamesByInviteCode.begin(); codeIt != gamesByInviteCode.end();) {
        codeIt =
                (codeIt->second == it->first) ? gamesByInviteCode.erase(codeIt) : std::next(codeIt);
    }
    games.erase(it);
}

bool Lobby::leaveGame(uint16_t clientId) {
    std::shared_ptr<GameLoop> game;
    {
        std::lock_guard<std::mutex> lock(lobbyMtx);
        const auto playerIt = playerGames.find(clientId);
        if (playerIt == playerGames.end()) {
            return false;
        }

        const auto gameIt = games.find(playerIt->second);
        if (gameIt != games.end()) {
            game = gameIt->second;
        }
        playerGames.erase(playerIt);
    }

    if (game) {
        game->disconnectAndStopIfEmpty(clientId);
        unloadIfEmpty(game);
    }
    return true;
}

CreateGameResult Lobby::createGame(uint16_t playerId, const std::string& playerName,
                                   const std::string& gameName, uint8_t maxPlayers,
                                   const CharacterAppearance& appearance, const std::string& mapId,
                                   bool cheatsEnabled) {
    // El mundo se pide antes de tomar el lock: la primera vez hay que leer y validar el archivo.
    std::shared_ptr<const WorldMap> world;
    try {
        world = mapCatalog.get(mapId);
    } catch (const MapLoadError& error) {
        std::cerr << "No se pudo crear la partida: " << error.what() << std::endl;
        return CreateGameResult{GameResultCode::INVALID_MAP, 0, {}, {}, 0};
    }

    std::lock_guard<std::mutex> lock(lobbyMtx);

    if (playerGames.find(playerId) != playerGames.end()) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, 0, {}, {}, 0};
    }

    const std::optional<uint16_t> allocatedId = allocateGameId();
    if (!allocatedId.has_value()) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, 0, {}, {}, 0};
    }
    const uint16_t id = *allocatedId;

    // El cliente no decide el tamaño de la partida más allá del límite del servidor.
    const auto serverLimit = static_cast<uint8_t>(
            std::min<uint16_t>(config.game.max_players, std::numeric_limits<uint8_t>::max()));
    const uint8_t clampedMaxPlayers =
            std::clamp<uint8_t>(maxPlayers, 1, std::max<uint8_t>(serverLimit, 1));

    GameInfo info;
    info.id = id;
    info.gameName = gameName;
    info.ownerName = playerName;
    info.maxPlayers = clampedMaxPlayers;
    info.mapId = mapCatalog.resolveId(mapId);
    info.cheatsEnabled = cheatsEnabled;

    auto newGameLoop = std::make_shared<GameLoop>(config, info, world);
    if (!newGameLoop->addPlayer(playerId, playerName, nullptr, appearance)) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, id, {}, {}, 0};
    }

    if (autoStartGameLoops) {
        newGameLoop->startIfNeeded();
    }

    const std::string sessionToken = newGameLoop->getSessionToken(playerName);
    const std::string inviteCode = generateInviteCode();
    if (store != nullptr) {
        newGameLoop->enablePersistence(store, inviteCode);
        // Se guarda ya para que la partida aparezca en "Retomar" sin esperar a que termine un día
        // o se vacíe.
        newGameLoop->saveNow();
    }
    games.emplace(id, newGameLoop);
    gamesByInviteCode.emplace(inviteCode, id);
    playerGames[playerId] = id;

    return CreateGameResult{GameResultCode::OK, id, inviteCode, sessionToken, clampedMaxPlayers};
}

JoinGameResult Lobby::joinGame(const std::string& inviteCode, uint16_t playerId,
                               const std::string& playerName, const std::string& sessionToken,
                               const CharacterAppearance& appearance) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    if (playerGames.find(playerId) != playerGames.end()) {
        return JoinGameResult{GameResultCode::INVALID_OPERATION, 0, {}};
    }

    const std::string code = normalizeInviteCode(inviteCode);
    auto codeIt = gamesByInviteCode.find(code);
    if (codeIt == gamesByInviteCode.end()) {
        // No está en memoria: puede ser una partida guardada en disco.
        const GameResultCode loaded = loadSavedGame(code);
        if (loaded != GameResultCode::OK) {
            return JoinGameResult{loaded, 0, {}};
        }
        codeIt = gamesByInviteCode.find(code);
    }
    const uint16_t gameId = codeIt->second;

    auto it = games.find(gameId);
    if (it == games.end()) {
        return JoinGameResult{GameResultCode::GAME_NOT_FOUND, 0, {}};
    }

    const std::shared_ptr<GameLoop> gameLoop = it->second;
    const GameResultCode result =
            gameLoop->joinPlayer(playerId, playerName, sessionToken, nullptr, appearance);
    if (result != GameResultCode::OK) {
        return JoinGameResult{result, 0, {}};
    }

    playerGames[playerId] = gameId;
    if (autoStartGameLoops) {
        gameLoop->startIfNeeded();
    }
    return JoinGameResult{GameResultCode::OK, gameId, gameLoop->getSessionToken(playerName)};
}

GameResultCode Lobby::convertToMultiplayer(uint16_t clientId, uint8_t maxPlayers) {
    std::lock_guard<std::mutex> lock(lobbyMtx);
    const auto playerIt = playerGames.find(clientId);
    if (playerIt == playerGames.end()) {
        return GameResultCode::INVALID_OPERATION;
    }
    const auto gameIt = games.find(playerIt->second);
    if (gameIt == games.end()) {
        return GameResultCode::GAME_NOT_FOUND;
    }
    const auto serverLimit = static_cast<uint8_t>(
            std::min<std::uint16_t>(config.game.max_players, std::numeric_limits<uint8_t>::max()));
    const uint8_t clamped = std::clamp<uint8_t>(maxPlayers, 2, std::max<uint8_t>(serverLimit, 2));
    return gameIt->second->convertToMultiplayer(clientId, clamped);
}

GameResultCode Lobby::quitGame(uint16_t clientId) {
    return leaveGame(clientId) ? GameResultCode::OK : GameResultCode::INVALID_OPERATION;
}

std::vector<GameInfo> Lobby::getListGames() const {
    std::vector<GameInfo> list;
    std::unordered_set<std::string> activeInviteCodes;

    {
        std::lock_guard<std::mutex> lock(lobbyMtx);
        list.reserve(games.size());
        activeInviteCodes.reserve(gamesByInviteCode.size());
        // cppcheck-suppress useStlAlgorithm
        std::transform(games.begin(), games.end(), std::back_inserter(list),
                       [](const auto& entry) { return entry.second->toGameInfo(); });
        for (const auto& entry: gamesByInviteCode) {
            activeInviteCodes.insert(entry.first);
        }
    }

    if (store == nullptr) {
        return list;
    }

    // El acceso a disco se hace fuera del mutex del lobby. Las escrituras del SaveStore son
    // atómicas, así que se observa el save anterior o el nuevo, nunca uno a medio escribir.
    for (const SaveData& saved: store->list()) {
        if (activeInviteCodes.count(saved.inviteCode) != 0) {
            continue;
        }

        GameInfo info;
        // Las partidas descargadas no tienen un GameLoop/ID de runtime. JOIN_GAME las identifica
        // por inviteCode y les asigna un ID nuevo cuando se cargan.
        info.id = 0;
        info.gameName = saved.game.gameName;
        info.ownerName = saved.game.ownerName;
        info.isMultiplayer = saved.game.mode == static_cast<uint8_t>(GameMode::MULTIPLAYER);
        info.maxPlayers = saved.game.maxPlayers;
        info.currentPlayers = 0;
        info.mapId = saved.game.mapId;
        list.push_back(std::move(info));
    }

    return list;
}

std::vector<SavedGameInfo> Lobby::getSavedGames() const {
    if (store == nullptr) {
        return {};
    }
    std::vector<SavedGameInfo> result;
    for (const SaveData& saved: store->list()) {
        SavedGameInfo info;
        info.inviteCode = saved.inviteCode;
        info.gameName = saved.game.gameName;
        info.playerName = saved.game.ownerName;
        info.cheatsEnabled = saved.game.cheatsEnabled;
        info.isMultiplayer = saved.game.mode == static_cast<uint8_t>(GameMode::MULTIPLAYER);
        info.maxPlayers = saved.game.maxPlayers;
        info.day = saved.clock.day;
        info.completed = std::all_of(saved.community.bundles.begin(), saved.community.bundles.end(),
                                     [](const BundleSave& bundle) { return bundle.completed; });
        info.elapsedSeconds = static_cast<uint32_t>(static_cast<uint64_t>(saved.clock.day - 1) *
                                                            config.game.day_duration_seconds() +
                                                    saved.clock.dayTimeSeconds);
        const auto ownerIt = std::find_if(
                saved.players.begin(), saved.players.end(),
                [&saved](const PlayerSave& player) { return player.name == saved.game.ownerName; });
        const PlayerSave* owner = ownerIt != saved.players.end() ?
                                        &(*ownerIt) :
                                        (!saved.players.empty() ? &saved.players.front() : nullptr);
        if (owner != nullptr) {
            info.appearance = CharacterAppearance{
                    owner->skinIndex,  owner->hairIndex, owner->hairColorIndex, owner->shirtIndex,
                    owner->pantsIndex, owner->hatIndex,  owner->accessoryIndex};
        }
        result.push_back(std::move(info));
    }
    return result;
}

std::shared_ptr<GameLoop> Lobby::getGameLoop(uint16_t gameId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto it = games.find(gameId);
    if (it == games.end()) {
        return nullptr;
    }
    return it->second;
}

std::shared_ptr<GameLoop> Lobby::getGameForPlayer(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto it = playerGames.find(clientId);
    if (it == playerGames.end()) {
        return nullptr;
    }

    auto gameIt = games.find(it->second);
    if (gameIt == games.end()) {
        return nullptr;
    }

    return gameIt->second;
}

#include "Lobby.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "server/persistence/saveManager.h"

Lobby::Lobby(const GameConfig& config, bool autoStartGameLoops, std::filesystem::path saveRoot):
        config(config), autoStartGameLoops(autoStartGameLoops) {
    if (saveRoot.empty()) {
        return;
    }

    saveManager = std::make_unique<SaveManager>(std::move(saveRoot));
    for (const SavedGameMetadata& saved: saveManager->listSavedGames()) {
        if (!saved.inviteCode.empty()) {
            reservedInviteCodes.insert(normalizeInviteCode(saved.inviteCode));
        }
        if (saved.info.id >= nextId && saved.info.id < std::numeric_limits<uint16_t>::max()) {
            nextId = static_cast<uint16_t>(saved.info.id + 1);
        }
    }
}

Lobby::~Lobby() { stopAll(); }

namespace {
// Sin 0/O ni 1/I/L para que el código se pueda dictar sin confusiones.
constexpr char INVITE_CODE_ALPHABET[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
constexpr std::size_t INVITE_CODE_LENGTH = 6;
}  // namespace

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
    std::uniform_int_distribution<std::size_t> pick(0, sizeof(INVITE_CODE_ALPHABET) - 2);
    std::string code;
    do {
        code.clear();
        for (std::size_t i = 0; i < INVITE_CODE_LENGTH; ++i) {
            code.push_back(INVITE_CODE_ALPHABET[pick(entropy)]);
        }
    } while (gamesByInviteCode.count(code) != 0 || reservedInviteCodes.count(code) != 0);
    return code;
}

void Lobby::stopAll() {
    std::vector<std::shared_ptr<GameLoop>> gamesToStop;
    {
        std::lock_guard<std::mutex> lock(lobbyMtx);
        gamesToStop.reserve(games.size());
        for (const auto& [id, loop]: games) {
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
    }
    return true;
}

CreateGameResult Lobby::createGame(uint16_t playerId, const std::string& playerName,
                                   const std::string& gameName, uint8_t maxPlayers,
                                   const CharacterAppearance& appearance,
                                   const std::string& mapId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    if (playerGames.find(playerId) != playerGames.end()) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, 0, {}, {}, 0};
    }

    const uint16_t id = nextId++;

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
    info.mapId = mapId.empty() ? "default" : mapId;

    auto newGameLoop = std::make_shared<GameLoop>(config, info);
    if (!newGameLoop->addPlayer(playerId, playerName, nullptr, appearance)) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, id, {}, {}, 0};
    }

    if (autoStartGameLoops) {
        newGameLoop->startIfNeeded();
    }

    const std::string sessionToken = newGameLoop->getSessionToken(playerName);
    const std::string inviteCode = generateInviteCode();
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

    const auto codeIt = gamesByInviteCode.find(normalizeInviteCode(inviteCode));
    if (codeIt == gamesByInviteCode.end()) {
        return JoinGameResult{GameResultCode::INVALID_INVITE_CODE, 0, {}};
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

GameResultCode Lobby::convertToMultiplayer(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);
    const auto playerIt = playerGames.find(clientId);
    if (playerIt == playerGames.end()) {
        return GameResultCode::INVALID_OPERATION;
    }
    const auto gameIt = games.find(playerIt->second);
    if (gameIt == games.end()) {
        return GameResultCode::GAME_NOT_FOUND;
    }
    return gameIt->second->convertToMultiplayer(clientId);
}

GameResultCode Lobby::quitGame(uint16_t clientId) {
    return leaveGame(clientId) ? GameResultCode::OK : GameResultCode::INVALID_OPERATION;
}

std::vector<GameInfo> Lobby::getListGames() const {
    std::vector<GameInfo> list;
    std::unordered_set<uint16_t> activeGameIds;

    {
        std::lock_guard<std::mutex> lock(lobbyMtx);
        list.reserve(games.size());
        activeGameIds.reserve(games.size());
        for (const auto& [id, gameLoop]: games) {
            list.push_back(gameLoop->toGameInfo());
            activeGameIds.insert(id);
        }
    }

    if (saveManager) {
        const std::vector<SavedGameMetadata> savedGames = saveManager->listSavedGames();
        for (const SavedGameMetadata& saved: savedGames) {
            if (activeGameIds.count(saved.info.id) == 0) {
                list.push_back(saved.info);
            }
        }
    }

    std::sort(list.begin(), list.end(),
              [](const GameInfo& left, const GameInfo& right) { return left.id < right.id; });
    return list;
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

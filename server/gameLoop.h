#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/lobby/GameInfo.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/queue.h"
#include "common/snapshots/Snapshot.h"
#include "common/thread.h"
#include "server/commands/GameCommand.h"
#include "server/gameMode.h"
#include "server/gameState.h"
#include "server/model/entities/player.h"
#include "server/model/gameWorld.h"
#include "server/network/GameLoopOutbound.h"
#include "server/network/SenderMessages/OutGoingMessages.h"

class ISaveStore;
struct SaveData;

class GameLoop final: public Thread {
private:
    mutable std::mutex loopMtx;
    std::mutex lifecycleMtx;
    std::atomic<bool> stopped{false};
    std::atomic<bool> saveRequested_{false};
    GameWorld gameWorld;
    Queue<std::unique_ptr<GameCommand>> commandQueue;
    std::unordered_map<std::string, std::string> sessionTokens;  // nombre -> token
    std::unordered_map<uint16_t, std::shared_ptr<OutgoingQueue>> senders;
    GameState lastDayEndState{GameState::ACTIVE};
    GameLoopOutbound outbound;
    ISaveStore* saveStore{nullptr};  // no es dueño; vive más que la partida (lo posee main)
    std::string saveInviteCode;

    // Guarda la partida. El lock se pasa explícitamente para que el invariante sea verificable.
    bool writeSaveLocked(const std::unique_lock<std::mutex>& lock) const;

    void startLocked();
    void requestStop();

public:
    // `world` es el mundo que se juega en esta partida (compartido y de solo lectura).
    GameLoop(const GameConfig& config, const GameInfo& info, std::shared_ptr<const WorldMap> world);
    ~GameLoop() override;

    GameLoop(const GameLoop&) = delete;
    GameLoop& operator=(const GameLoop&) = delete;
    GameLoop(GameLoop&&) = delete;
    GameLoop& operator=(GameLoop&&) = delete;

    void addSender(uint16_t clientId, std::shared_ptr<OutgoingQueue> sender);
    void removeSender(uint16_t clientId);

    // Devuelve false si la cola de comandos está llena (el comando se descarta).
    bool pushCommand(std::unique_ptr<GameCommand> command);
    bool processPendingCommands();

    void updateTick(float deltaTime);
    void sendDayEndMessages();
    void sendSnapshots();
    void sendNotifications();
    void sendChatMessages();
    void sendGiftMessages();
    std::vector<std::pair<uint16_t, Snapshot>> makeSnapshots() const;

    bool addPlayer(uint16_t playerId, const std::string& playerName,
                   std::shared_ptr<OutgoingQueue> sender = nullptr,
                   const CharacterAppearance& appearance = {});
    // Un jugador nuevo recibe un token de sesión (ver getSessionToken). Para reconectarse a un
    // jugador desconectado hay que presentar ese token.
    GameResultCode joinPlayer(uint16_t playerId, const std::string& playerName,
                              const std::string& sessionToken = {},
                              std::shared_ptr<OutgoingQueue> sender = nullptr,
                              const CharacterAppearance& appearance = {});
    std::string getSessionToken(const std::string& playerName) const;
    // Devuelve true si la partida quedó sin jugadores conectados.
    bool onPlayerDisconnected(uint16_t clientId);
    void disconnectAndStopIfEmpty(uint16_t clientId);
    // Pasa la partida a modo multijugador. Solo el dueño (el creador) puede hacerlo.
    GameResultCode convertToMultiplayer(uint16_t clientId, uint8_t maxPlayers);

    bool executeGameCommand(uint16_t clientId, GameCommand& command);

    // Persistencia. Con un store configurado, la partida se guarda sola al cerrar cada día; el
    // código de invitación nombra el archivo.
    void enablePersistence(ISaveStore* store, std::string inviteCode);
    // Guarda ahora (al apagar el servidor). false si no hay persistencia o falló el guardado.
    bool saveNow();
    // Restaura el estado y los tokens de sesión desde un guardado. Lanza SaveError si es inválido;
    // en ese caso la partida queda a medias y hay que descartarla.
    void restoreFromSave(const SaveData& save);

    GameInfo toGameInfo() const;
    uint8_t getConnectedPlayerCount() const;
    uint8_t getMaxPlayers() const;
    GameState getState() const;
    GameMode getMode() const;
    bool isPlayerConnected(uint16_t id) const;
    bool hasConnectedPlayers() const;
    uint32_t getCurrentDay() const;
    std::optional<Player> getPlayerCopy(uint16_t id) const;
    bool withPlayer(uint16_t id, const std::function<void(Player&)>& fn);
    void finish();
    std::optional<Snapshot> getLastSnapshot() const;

    void withGameWorld(const std::function<void(GameWorld&)>& fn);
    void withConstGameWorld(const std::function<void(const GameWorld&)>& fn) const;

    void start() override;
    void startIfNeeded();
    void run() override;
    void stop() override;
    void stopAndJoin();
};

#endif

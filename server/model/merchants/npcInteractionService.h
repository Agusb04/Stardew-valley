#ifndef NPC_INTERACTION_SERVICE_H
#define NPC_INTERACTION_SERVICE_H

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

#include "common/config/game_config.h"
#include "common/constants/model/AnimalType.h"
#include "common/constants/model/PointOfInterest.h"
#include "server/model/map/gameMap.h"
#include "server/model/merchants/merchant.h"
#include "server/model/merchants/merchantManager.h"
#include "server/model/merchants/tradePriceResolver.h"

class AnimalTradeService;

enum class NpcInteractionStatus : uint8_t {
    SUCCESS,
    NOT_A_MERCHANT,
    OUT_OF_RANGE,
    NO_ACTIVE_CHAT,
    INVALID_COMMAND,
};

// SUCCESS significa que la interacción se procesó y generó una respuesta.
// El resultado comercial (compra/venta) se explica en message.
struct NpcInteractionResult {
    NpcInteractionStatus status{NpcInteractionStatus::SUCCESS};
    std::string npcName;
    std::string message;

    bool succeeded() const { return status == NpcInteractionStatus::SUCCESS; }
};

// Resuelve el click y el chat con los NPC comerciantes.
// Guarda una conversación activa por jugador y valida la proximidad en cada comando.
class NpcInteractionService {
public:
    static constexpr float INTERACTION_RADIUS = 5.0F;

    explicit NpcInteractionService(const GameConfig& config,
                                   AnimalTradeService* animalTrades = nullptr);

    void setMerchant(PointOfInterest poi, Merchant merchant);
    const Merchant* findMerchant(PointOfInterest poi) const;

    // Actualiza el día del mercado. Robin rota su catálogo en base a este valor.
    void setDay(uint32_t day);
    void setMarketModifiers(float buy, float sell);

    NpcInteractionResult interact(uint16_t playerId, const Player& player, const GameMap& map,
                                  PointOfInterest poi);
    NpcInteractionResult handleCommand(uint16_t playerId, Player& player, const GameMap& map,
                                       const std::string& text);

    void closeChat(uint16_t playerId);
    // Cierra la conversación si el jugador ya se alejó del comerciante. Devuelve el nombre del
    // comerciante si la cerró (para avisarle), o nada si no había conversación o sigue cerca.
    std::optional<std::string> closeIfOutOfRange(uint16_t playerId, const Player& player,
                                                 const GameMap& map);
    bool hasActiveChat(uint16_t playerId) const;
    std::optional<PointOfInterest> getActiveChat(uint16_t playerId) const;

private:
    const GameConfig& config;
    TradePriceResolver priceResolver;
    MerchantManager manager;
    AnimalTradeService* animalTrades;
    std::unordered_map<PointOfInterest, Merchant> merchants;
    std::unordered_map<uint16_t, PointOfInterest> activeChats;
    uint32_t currentDay{1};

    static bool isInRange(const Player& player, const GameMap& map, PointOfInterest poi);
};

#endif  // NPC_INTERACTION_SERVICE_H

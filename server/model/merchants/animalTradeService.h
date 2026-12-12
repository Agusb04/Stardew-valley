#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "common/config/game_config.h"
#include "common/constants/model/AnimalType.h"
#include "server/model/merchants/merchantCommandParser.h"
#include "server/model/merchants/npcInteractionService.h"
#include "server/model/merchants/tradePriceResolver.h"

class Farm;
class Player;

// Compra y venta de animales de Marnie. Dueño de la granja que muta, para que
// el servicio de chat no necesite conocerla.
class AnimalTradeService {
private:
    const GameConfig& config;
    TradePriceResolver prices;
    Farm& farm;

    NpcInteractionResult buy(Player& player, AnimalType type, uint32_t quantity) const;
    NpcInteractionResult sell(Player& player, AnimalType type, uint32_t quantity) const;

public:
    AnimalTradeService(const GameConfig& config, Farm& farm);

    void setMarketModifiers(float buyModifier, float sellModifier);

    // nullopt si el producto no es un animal; si lo es, consume el comando.
    std::optional<NpcInteractionResult> handle(Player& player, MerchantCommandType type,
                                               const std::string& product, uint32_t quantity) const;
};

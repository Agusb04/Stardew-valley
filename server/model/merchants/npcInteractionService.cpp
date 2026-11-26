#include "server/model/merchants/npcInteractionService.h"

#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <utility>

#include "common/constants/model/ItemId.h"
#include "common/constants/model/QualityLevel.h"
#include "server/model/farming/farm.h"
#include "server/model/merchants/animalTradeService.h"
#include "server/model/merchants/marketCatalog.h"
#include "server/model/merchants/merchantCommandParser.h"
#include "server/model/merchants/tradeMessages.h"

NpcInteractionService::NpcInteractionService(const GameConfig& config,
                                             AnimalTradeService* animalTrades):
        config(config), priceResolver(config), manager(config), animalTrades(animalTrades) {
    merchants.emplace(PointOfInterest::MARKET_PIERRE, MarketCatalog::pierre());
    merchants.emplace(PointOfInterest::MARKET_CLINT, MarketCatalog::clint());
    merchants.emplace(PointOfInterest::MARKET_MARNIE, MarketCatalog::marnie());
    merchants.emplace(PointOfInterest::MARKET_ROBIN, MarketCatalog::robin(currentDay));
}

void NpcInteractionService::setMerchant(PointOfInterest poi, Merchant merchant) {
    merchants.insert_or_assign(poi, std::move(merchant));
}

void NpcInteractionService::setDay(uint32_t day) {
    currentDay = day;
    setMerchant(PointOfInterest::MARKET_ROBIN, MarketCatalog::robin(currentDay));
}

void NpcInteractionService::setMarketModifiers(float buy, float sell) {
    priceResolver.setModifiers(buy, sell);
    manager.setMarketModifiers(buy, sell);
    if (animalTrades != nullptr) {
        animalTrades->setMarketModifiers(buy, sell);
    }
}

const Merchant* NpcInteractionService::findMerchant(PointOfInterest poi) const {
    const auto merchant = merchants.find(poi);
    return merchant == merchants.end() ? nullptr : &merchant->second;
}

bool NpcInteractionService::isInRange(const Player& player, const GameMap& map,
                                      PointOfInterest poi) const {
    return GameMap::isInInteractionRange(player.getMapPosition(), map.getPoiPosition(poi),
                                         INTERACTION_RADIUS);
}

NpcInteractionResult NpcInteractionService::interact(uint16_t playerId, const Player& player,
                                                     const GameMap& map, PointOfInterest poi) {
    const Merchant* merchant = findMerchant(poi);
    if (merchant == nullptr) {
        return {NpcInteractionStatus::NOT_A_MERCHANT, {}, "Ese NPC no es un comerciante."};
    }

    if (!isInRange(player, map, poi)) {
        return {NpcInteractionStatus::OUT_OF_RANGE, merchant->getName(),
                "Estás demasiado lejos de " + merchant->getName() + "."};
    }

    activeChats[playerId] = poi;
    return {NpcInteractionStatus::SUCCESS, merchant->getName(),
            "Hola, soy " + merchant->getName() +
                    ". Usá /consultar_catalogo, /comprar <producto> <cantidad> o /vender "
                    "<producto> <cantidad>."};
}

NpcInteractionResult NpcInteractionService::handleCommand(uint16_t playerId, Player& player,
                                                          const GameMap& map,
                                                          const std::string& text) {
    const auto activeChat = activeChats.find(playerId);
    if (activeChat == activeChats.end()) {
        return {NpcInteractionStatus::NO_ACTIVE_CHAT,
                {},
                "No estás hablando con ningún comerciante."};
    }

    const Merchant* merchant = findMerchant(activeChat->second);
    if (merchant == nullptr) {
        activeChats.erase(activeChat);
        return {NpcInteractionStatus::NO_ACTIVE_CHAT,
                {},
                "No estás hablando con ningún comerciante."};
    }

    if (!isInRange(player, map, activeChat->second)) {
        // Al alejarse la conversación termina: el chat vuelve a ser el común.
        const std::string name = merchant->getName();
        activeChats.erase(activeChat);
        return {NpcInteractionStatus::OUT_OF_RANGE, name, "Te alejaste de " + name + "."};
    }

    const auto command = MerchantCommandParser::parse(text);
    if (!command.has_value()) {
        return {NpcInteractionStatus::INVALID_COMMAND, merchant->getName(),
                invalidCommandMessage()};
    }

    if (animalTrades != nullptr && activeChat->second == PointOfInterest::MARKET_MARNIE) {
        const auto animalResult =
                animalTrades->handle(player, command->type, command->product, command->quantity);
        if (animalResult.has_value()) {
            return *animalResult;
        }
    }

    switch (command->type) {
        case MerchantCommandType::CONSULT_CATALOG:
            return {NpcInteractionStatus::SUCCESS, merchant->getName(),
                    catalogMessage(*merchant, priceResolver, command->product)};
        case MerchantCommandType::BUY: {
            const TradeResult result =
                    manager.buy(player, *merchant, command->product, command->quantity);
            return {NpcInteractionStatus::SUCCESS, merchant->getName(),
                    tradeResultMessage(result, MerchantCommandType::BUY)};
        }
        case MerchantCommandType::SELL: {
            const TradeResult result =
                    manager.sell(player, *merchant, command->product, command->quantity);
            return {NpcInteractionStatus::SUCCESS, merchant->getName(),
                    tradeResultMessage(result, MerchantCommandType::SELL)};
        }
    }

    return {NpcInteractionStatus::INVALID_COMMAND, merchant->getName(), invalidCommandMessage()};
}

void NpcInteractionService::closeChat(uint16_t playerId) { activeChats.erase(playerId); }

std::optional<std::string> NpcInteractionService::closeIfOutOfRange(uint16_t playerId,
                                                                    const Player& player,
                                                                    const GameMap& map) {
    const auto activeChat = activeChats.find(playerId);
    if (activeChat == activeChats.end() || isInRange(player, map, activeChat->second)) {
        return std::nullopt;
    }
    const Merchant* merchant = findMerchant(activeChat->second);
    std::string name = merchant != nullptr ? merchant->getName() : std::string();
    activeChats.erase(activeChat);
    return name;
}

bool NpcInteractionService::hasActiveChat(uint16_t playerId) const {
    return activeChats.find(playerId) != activeChats.end();
}

std::optional<PointOfInterest> NpcInteractionService::getActiveChat(uint16_t playerId) const {
    const auto activeChat = activeChats.find(playerId);
    if (activeChat == activeChats.end()) {
        return std::nullopt;
    }
    return activeChat->second;
}

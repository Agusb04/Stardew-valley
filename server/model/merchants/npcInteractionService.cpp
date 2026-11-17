#include "server/model/merchants/npcInteractionService.h"

#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <utility>

#include "common/constants/model/QualityLevel.h"
#include "common/items/ItemId.h"
#include "server/model/farming/farm.h"
#include "server/model/merchants/marketCatalog.h"
#include "server/model/merchants/merchantCommandParser.h"
#include "server/model/merchants/tradeMessages.h"

namespace {

std::optional<AnimalType> animalFromProduct(const std::string& product) {
    if (product == "vaca" || product == "vacas" || product == "cow" || product == "cows") {
        return AnimalType::COW;
    }
    if (product == "gallina" || product == "gallinas" || product == "chicken" ||
        product == "chickens") {
        return AnimalType::CHICKEN;
    }
    return std::nullopt;
}

ItemId animalItem(AnimalType type) {
    return type == AnimalType::COW ? ItemId::COW : ItemId::CHICKEN;
}

const char* animalName(AnimalType type) { return type == AnimalType::COW ? "vaca" : "gallina"; }

std::size_t countAnimals(const Farm& farm, AnimalType type) {
    return static_cast<std::size_t>(
            std::count_if(farm.getAnimals().begin(), farm.getAnimals().end(),
                          [type](const FarmAnimal& animal) { return animal.getType() == type; }));
}

}  // namespace

NpcInteractionService::NpcInteractionService(const GameConfig& config, Farm* farm):
        config(config), priceResolver(config), manager(config), farm(farm) {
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
        return {NpcInteractionStatus::OUT_OF_RANGE, merchant->getName(),
                "Te alejaste de " + merchant->getName() + "."};
    }

    const auto command = MerchantCommandParser::parse(text);
    if (!command.has_value()) {
        return {NpcInteractionStatus::INVALID_COMMAND, merchant->getName(),
                invalidCommandMessage()};
    }

    if (farm != nullptr && activeChat->second == PointOfInterest::MARKET_MARNIE) {
        const std::optional<AnimalType> animal = animalFromProduct(command->product);
        if (animal.has_value()) {
            return command->type == MerchantCommandType::BUY ?
                           buyAnimal(player, *animal, command->quantity) :
                           sellAnimal(player, *animal, command->quantity);
        }
    }

    switch (command->type) {
        case MerchantCommandType::CONSULT_CATALOG:
            return {NpcInteractionStatus::SUCCESS, merchant->getName(),
                    catalogMessage(*merchant, priceResolver)};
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

NpcInteractionResult NpcInteractionService::buyAnimal(Player& player, AnimalType type,
                                                      uint32_t quantity) const {
    if (quantity == 0) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "Cantidad inválida."};
    }

    const auto configIt = config.animals.find(type);
    if (configIt == config.animals.end()) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "Ese animal no está disponible."};
    }
    if (countAnimals(*farm, type) + quantity > configIt->second.max_per_farm) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No caben tantos animales en la granja."};
    }

    const auto unitPrice = priceResolver.getBuyPrice(animalItem(type));
    if (!unitPrice.has_value()) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No hay precio disponible."};
    }
    const uint64_t total64 = static_cast<uint64_t>(*unitPrice) * quantity;
    if (total64 > std::numeric_limits<uint32_t>::max() ||
        player.getGoldenCoins() < static_cast<uint32_t>(total64)) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No tenés suficiente oro."};
    }

    for (uint32_t i = 0; i < quantity; ++i) {
        farm->addAnimal(type, player.getPosition());
    }
    player.deductGoldenCoins(static_cast<uint32_t>(total64));
    return {NpcInteractionStatus::SUCCESS, "Marnie",
            std::string("Compraste ") + std::to_string(quantity) + " " +
                    (quantity == 1 ? animalName(type) :
                                     (type == AnimalType::COW ? "vacas" : "gallinas")) +
                    " por " + std::to_string(total64) + " monedas."};
}

NpcInteractionResult NpcInteractionService::sellAnimal(Player& player, AnimalType type,
                                                       uint32_t quantity) const {
    if (quantity == 0) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "Cantidad inválida."};
    }
    if (countAnimals(*farm, type) < quantity) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No tenés tantos animales."};
    }

    const auto unitPrice = priceResolver.getSellPrice(animalItem(type), QualityLevel::BASE);
    if (!unitPrice.has_value()) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No hay precio disponible."};
    }
    const uint64_t total64 = static_cast<uint64_t>(*unitPrice) * quantity;
    if (total64 > std::numeric_limits<uint32_t>::max()) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "Precio fuera de rango."};
    }

    for (uint32_t i = 0; i < quantity; ++i) {
        farm->removeAnimal(type);
    }
    player.addGoldenCoins(static_cast<uint32_t>(total64));
    return {NpcInteractionStatus::SUCCESS, "Marnie",
            std::string("Vendiste ") + std::to_string(quantity) + " " +
                    (type == AnimalType::COW ? "vaca(s)" : "gallina(s)") + " por " +
                    std::to_string(total64) + " monedas."};
}

void NpcInteractionService::closeChat(uint16_t playerId) { activeChats.erase(playerId); }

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

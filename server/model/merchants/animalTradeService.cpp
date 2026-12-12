#include "server/model/merchants/animalTradeService.h"

#include <algorithm>
#include <limits>
#include <string>

#include "common/constants/model/ItemId.h"
#include "common/constants/model/QualityLevel.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/items/itemFactory.h"

namespace {

const char* productKey(AnimalType type) { return type == AnimalType::COW ? "vacas" : "gallinas"; }

ItemId animalItem(AnimalType type) {
    return type == AnimalType::COW ? ItemId::COW : ItemId::CHICKEN;
}

const char* singularName(AnimalType type) { return type == AnimalType::COW ? "vaca" : "gallina"; }

std::size_t countAnimals(const Farm& farm, AnimalType type) {
    return static_cast<std::size_t>(
            std::count_if(farm.getAnimals().begin(), farm.getAnimals().end(),
                          [type](const FarmAnimal& animal) { return animal.getType() == type; }));
}

}  // namespace

AnimalTradeService::AnimalTradeService(const GameConfig& config, Farm& farm):
        config(config), prices(config), farm(farm) {}

void AnimalTradeService::setMarketModifiers(float buyModifier, float sellModifier) {
    prices.setModifiers(buyModifier, sellModifier);
}

std::optional<NpcInteractionResult> AnimalTradeService::handle(Player& player,
                                                               MerchantCommandType type,
                                                               const std::string& product,
                                                               uint32_t quantity) const {
    const std::string key = product;
    AnimalType animalType;
    if (key == "vaca" || key == "vacas" || key == "cow" || key == "cows") {
        animalType = AnimalType::COW;
    } else if (key == "gallina" || key == "gallinas" || key == "chicken" || key == "chickens") {
        animalType = AnimalType::CHICKEN;
    } else {
        return std::nullopt;
    }

    if (type == MerchantCommandType::BUY) {
        return buy(player, animalType, quantity);
    }
    return sell(player, animalType, quantity);
}

NpcInteractionResult AnimalTradeService::buy(Player& player, AnimalType type,
                                             uint32_t quantity) const {
    if (quantity == 0) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "Cantidad inválida."};
    }

    const auto configIt = config.animals.find(type);
    if (configIt == config.animals.end()) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "Ese animal no está disponible."};
    }
    // Los animales comprados van al inventario hasta que el jugador los coloque en la granja:
    // cuentan para el máximo tanto los que ya están sueltos como los que lleva encima.
    if (countAnimals(farm, type) + player.countItem(static_cast<uint16_t>(animalItem(type))) +
                quantity >
        configIt->second.max_per_farm) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No caben tantos animales en la granja."};
    }

    const auto unitPrice = prices.getBuyPrice(animalItem(type));
    if (!unitPrice.has_value()) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No hay precio disponible."};
    }
    const uint64_t total64 = static_cast<uint64_t>(*unitPrice) * quantity;
    if (total64 > std::numeric_limits<uint32_t>::max() ||
        player.getGoldenCoins() < static_cast<uint32_t>(total64)) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No tenés suficiente oro."};
    }

    const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(animalItem(type)));
    if (!item.has_value() || !player.addQuantity(*item, quantity)) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No tenés lugar en el inventario."};
    }
    player.deductGoldenCoins(static_cast<uint32_t>(total64));
    return {NpcInteractionStatus::SUCCESS, "Marnie",
            std::string("Compraste ") + std::to_string(quantity) + " " +
                    (quantity == 1 ? singularName(type) : productKey(type)) + " por " +
                    std::to_string(total64) +
                    " monedas. Están en tu inventario: colocalos en la granja."};
}

NpcInteractionResult AnimalTradeService::sell(Player& player, AnimalType type,
                                              uint32_t quantity) const {
    if (quantity == 0) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "Cantidad inválida."};
    }
    if (countAnimals(farm, type) < quantity) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No tenés tantos animales."};
    }

    const auto unitPrice = prices.getSellPrice(animalItem(type), QualityLevel::BASE);
    if (!unitPrice.has_value()) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "No hay precio disponible."};
    }
    const uint64_t total64 = static_cast<uint64_t>(*unitPrice) * quantity;
    if (total64 > std::numeric_limits<uint32_t>::max()) {
        return {NpcInteractionStatus::SUCCESS, "Marnie", "Precio fuera de rango."};
    }

    for (uint32_t i = 0; i < quantity; ++i) {
        farm.removeAnimal(type);
    }
    player.addGoldenCoins(static_cast<uint32_t>(total64));
    return {NpcInteractionStatus::SUCCESS, "Marnie",
            std::string("Vendiste ") + std::to_string(quantity) + " " + singularName(type) +
                    "(s) por " + std::to_string(total64) + " monedas."};
}

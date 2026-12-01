#include "server/model/merchants/tradeMessages.h"

#include <cstdint>
#include <optional>
#include <string>

#include "server/model/items/ItemCatalog.h"
#include "server/model/items/ItemDefinition.h"

namespace {

std::string coins(uint32_t amount) {
    return std::to_string(amount) + (amount == 1 ? " moneda" : " monedas");
}

std::string itemName(const std::optional<ItemId>& itemId) {
    if (!itemId.has_value()) {
        return "ese ítem";
    }
    const ItemDefinition* definition = ItemCatalog::getInstance().getDefinition(*itemId);
    return definition == nullptr ? "ese ítem" : definition->name;
}

std::string successMessage(const TradeResult& result, MerchantCommandType type) {
    const std::string verb = type == MerchantCommandType::SELL ? "Vendiste " : "Compraste ";
    std::string message = verb + std::to_string(result.quantity) + " x " + itemName(result.itemId) +
                          " por " + coins(result.totalPrice);
    if (!result.mixedQuality) {
        message += " (" + coins(result.unitPrice) + " c/u)";
    }
    return message + ".";
}

}  // namespace

std::string tradeResultMessage(const TradeResult& result, MerchantCommandType type) {
    const std::string name = itemName(result.itemId);
    switch (result.status) {
        case TradeStatus::SUCCESS:
            return successMessage(result, type);
        case TradeStatus::INVALID_QUANTITY:
            return "No se pudo operar: la cantidad debe ser mayor a 0.";
        case TradeStatus::UNKNOWN_PRODUCT:
            return "No se pudo operar: el comerciante no conoce ese producto. Usá "
                   "/consultar_catalogo para ver los disponibles.";
        case TradeStatus::UNKNOWN_ITEM:
            return "No se pudo operar: el ítem no existe.";
        case TradeStatus::ITEM_NOT_OFFERED:
            return "No se pudo comprar: el comerciante no vende " + name + ".";
        case TradeStatus::ITEM_NOT_ACCEPTED:
            return "No se pudo vender: el comerciante no compra " + name + ".";
        case TradeStatus::PROTECTED_ITEM:
            return "No se pudo operar: " + name + " no se puede comerciar.";
        case TradeStatus::PRICE_UNAVAILABLE:
            return "No se pudo operar: " + name + " no tiene precio configurado.";
        case TradeStatus::PRICE_OVERFLOW:
            return "No se pudo operar: el monto total es demasiado grande.";
        case TradeStatus::INSUFFICIENT_GOLD:
            return "No se pudo comprar: no tenés oro suficiente para " +
                   std::to_string(result.quantity) + " x " + name + ".";
        case TradeStatus::INVENTORY_FULL:
            return "No se pudo comprar: tu inventario no tiene lugar para " +
                   std::to_string(result.quantity) + " x " + name + ".";
        case TradeStatus::INSUFFICIENT_ITEMS:
            return "No se pudo vender: no tenés " + std::to_string(result.quantity) + " x " + name +
                   ".";
    }
    return "No se pudo completar la operación.";
}

std::string invalidCommandMessage() {
    return "Comando inválido. Usá: /consultar_catalogo, /comprar <producto> <cantidad> o "
           "/vender <producto> <cantidad>.";
}

std::string catalogMessage(const Merchant& merchant, const TradePriceResolver& priceResolver,
                           const std::string& product) {
    std::string message = "Catálogo de " + merchant.getName() + ":";
    bool hasLines = false;
    for (const TradeOffer& offer: merchant.getOffers()) {
        if (!product.empty() && offer.productKey != product) {
            continue;
        }
        const auto buyPrice =
                offer.availableForPurchase ? priceResolver.getBuyPrice(offer.itemId) : std::nullopt;
        const auto sellPrice =
                offer.acceptedForSale ? priceResolver.getSellPrice(offer.itemId) : std::nullopt;
        if (!buyPrice.has_value() && !sellPrice.has_value()) {
            continue;
        }

        // El número tras el nombre es el id del ítem: el cliente lo usa para dibujar su sprite.
        message += "\n- " + offer.productKey + " (" + itemName(offer.itemId) + ") #" +
                   std::to_string(static_cast<unsigned>(offer.itemId)) + ":";
        if (buyPrice.has_value()) {
            message += " comprás a " + coins(*buyPrice) + ".";
        }
        if (sellPrice.has_value()) {
            message += " vendés a " + coins(*sellPrice) + ".";
        }
        hasLines = true;
    }
    if (!hasLines) {
        message += "\nNo hay productos disponibles.";
    }
    return message;
}

#include "server/model/merchants/marketCatalog.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/ItemId.h"
#include "common/map/FurnitureCatalog.h"
#include "server/model/merchants/tradeOffer.h"

namespace {

constexpr std::size_t ROBIN_PRODUCTS_PER_DAY = 7;

TradeOffer offer(std::string productKey, ItemId itemId, bool availableForPurchase,
                 bool acceptedForSale) {
    return TradeOffer{std::move(productKey), itemId, availableForPurchase, acceptedForSale};
}

const std::vector<TradeOffer>& robinPool() {
    static const std::vector<TradeOffer> pool = [] {
        std::vector<TradeOffer> offers{
                offer("cofre", ItemId::CHEST, true, false),
                offer("silla", ItemId::CHAIR, true, false),
                offer("cajon", ItemId::CRATE, true, false),
                offer("barril", ItemId::BARREL, true, false),
                offer("pozo", ItemId::WELL, true, false),
                offer("cuadro", ItemId::PAINTING, true, false),
                offer("estatua", ItemId::STATUE, true, false),
                offer("caja", ItemId::BOX, true, false),
                offer("barril_espadas", ItemId::SWORD_BARREL, true, false),
                offer("barril_agua", ItemId::WATER_BARREL, true, false),
                offer("flores", ItemId::FLOWERS, true, false),
                offer("flores_altas", ItemId::TALL_FLOWERS, true, false),
                offer("cuadro_grande", ItemId::LARGE_PAINTING, true, false),
                offer("viga", ItemId::BEAM, true, false),
                offer("valla", ItemId::FENCE, true, false),
        };
        // Todos los muebles de common/map/FurnitureCatalog también salen en la tienda.
        const std::vector<FurnitureDef>& furniture = furnitureCatalog();
        std::transform(furniture.begin(), furniture.end(), std::back_inserter(offers),
                       [](const FurnitureDef& item) {
                           return offer(item.productKey, static_cast<ItemId>(item.itemId), true,
                                        false);
                       });
        return offers;
    }();
    return pool;
}

}  // namespace

namespace MarketCatalog {

Merchant marnie() {
    return Merchant("Marnie", {
                                      offer("vacas", ItemId::COW, true, true),
                                      offer("gallinas", ItemId::CHICKEN, true, true),
                              });
}

Merchant clint() {
    return Merchant("Clint", {
                                     offer("carbon", ItemId::COAL, false, true),
                                     offer("lapislazuli", ItemId::LAPIS, false, true),
                                     offer("plata", ItemId::SILVER, false, true),
                                     offer("oro", ItemId::GOLD, false, true),
                             });
}

Merchant pierre() {
    return Merchant("Pierre",
                    {
                            offer("semilla_frutilla", ItemId::STRAWBERRY_SEED, true, false),
                            offer("semilla_cebolla_verdeo", ItemId::GREEN_ONION_SEED, true, false),
                            offer("semilla_papa", ItemId::POTATO_SEED, true, false),
                            offer("semilla_calabaza", ItemId::PUMPKIN_SEED, true, false),
                            offer("frutilla", ItemId::STRAWBERRY, false, true),
                            offer("cebolla_verdeo", ItemId::GREEN_ONION, false, true),
                            offer("papa", ItemId::POTATO, false, true),
                            offer("calabaza", ItemId::PUMPKIN, false, true),
                            offer("leche", ItemId::MILK, false, true),
                            offer("huevo", ItemId::EGG, false, true),
                    });
}

Merchant robin(uint32_t day) {
    const std::vector<TradeOffer>& pool = robinPool();
    const std::size_t count = std::min(ROBIN_PRODUCTS_PER_DAY, pool.size());

    std::vector<TradeOffer> offers;
    offers.reserve(count);
    if (pool.empty()) {
        return Merchant("Robin", std::move(offers));
    }

    const uint32_t zeroBasedDay = day == 0 ? 0 : day - 1;
    const std::size_t start = (static_cast<std::size_t>(zeroBasedDay) * count) % pool.size();
    for (std::size_t i = 0; i < count; ++i) {
        offers.push_back(pool[(start + i) % pool.size()]);
    }

    return Merchant("Robin", std::move(offers));
}

}  // namespace MarketCatalog

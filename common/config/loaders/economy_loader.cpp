#include "common/config/loaders/economy_loader.h"

#include <cstdint>
#include <stdexcept>
#include <string>

#include "common/config/parsing/toml_reader.h"

namespace config_detail {

void load_prices(const toml::table& root, GameConfig& config) {
    const toml::table& prices = require_table(root, "prices");

    for (const auto& [name, node]: prices) {
        const toml::table* price_table = node.as_table();
        if (price_table == nullptr) {
            throw std::runtime_error("Every entry in [prices] must be a table");
        }

        PriceConfig price;
        if (const auto buy = (*price_table)["buy"].value<std::int64_t>(); buy.has_value()) {
            price.buy_price = checked_uint32(*buy, "prices." + std::string(name.str()) + ".buy");
        }
        if (const auto sell = (*price_table)["sell"].value<std::int64_t>(); sell.has_value()) {
            price.sell_price = checked_uint32(*sell, "prices." + std::string(name.str()) + ".sell");
        }

        if (!price.buy_price.has_value() && !price.sell_price.has_value()) {
            throw std::runtime_error("[prices." + std::string(name.str()) +
                                     "] must define buy and/or sell");
        }

        config.prices.emplace(std::string(name.str()), price);
    }

    if (config.prices.empty()) {
        throw std::runtime_error("[prices] must contain at least one product");
    }
}

}  // namespace config_detail

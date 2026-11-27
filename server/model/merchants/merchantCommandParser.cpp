#include "server/model/merchants/merchantCommandParser.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <limits>
#include <sstream>
#include <string>

namespace {

std::string toLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

std::optional<uint32_t> parseQuantity(const std::string& token) {
    if (token.empty() || !std::all_of(token.begin(), token.end(), [](unsigned char character) {
            return std::isdigit(character) != 0;
        })) {
        return std::nullopt;
    }

    try {
        const uint64_t value = std::stoull(token);
        if (value > std::numeric_limits<uint32_t>::max()) {
            return std::nullopt;
        }
        return static_cast<uint32_t>(value);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

bool hasExtraTokens(std::istringstream& stream) {
    std::string extra;
    return static_cast<bool>(stream >> extra);
}

}  // namespace

std::optional<ParsedMerchantCommand> MerchantCommandParser::parse(const std::string& text) {
    std::istringstream stream(text);
    std::string command;
    if (!(stream >> command)) {
        return std::nullopt;
    }

    command = toLower(command);

    if (command == "/consultar_cofre") {
        if (hasExtraTokens(stream)) {
            return std::nullopt;
        }
        return ParsedMerchantCommand{MerchantCommandType::CONSULT_CATALOG, "cofre", 0};
    }

    if (command == "/consultar_catalogo") {
        if (hasExtraTokens(stream)) {
            return std::nullopt;
        }
        return ParsedMerchantCommand{MerchantCommandType::CONSULT_CATALOG, {}, 0};
    }

    MerchantCommandType type;
    if (command == "/comprar") {
        type = MerchantCommandType::BUY;
    } else if (command == "/vender") {
        type = MerchantCommandType::SELL;
    } else {
        return std::nullopt;
    }

    std::string product;
    std::string quantityToken;
    if (!(stream >> product >> quantityToken) || hasExtraTokens(stream)) {
        return std::nullopt;
    }

    const auto quantity = parseQuantity(quantityToken);
    if (!quantity.has_value()) {
        return std::nullopt;
    }

    return ParsedMerchantCommand{type, toLower(product), *quantity};
}

#ifndef MERCHANT_COMMAND_PARSER_H
#define MERCHANT_COMMAND_PARSER_H

#include <cstdint>
#include <optional>
#include <string>

enum class MerchantCommandType : uint8_t {
    CONSULT_CATALOG,
    BUY,
    SELL,
};

struct ParsedMerchantCommand {
    MerchantCommandType type{};
    std::string product;
    uint32_t quantity{0};
};

class MerchantCommandParser {
public:
    static std::optional<ParsedMerchantCommand> parse(const std::string& text);
};

#endif  // MERCHANT_COMMAND_PARSER_H

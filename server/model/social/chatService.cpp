#include "server/model/social/chatService.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string trim(const std::string& text) {
    size_t first = 0;
    size_t last = text.size();

    while (first < last && std::isspace(static_cast<unsigned char>(text[first]))) {
        first++;
    }

    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1]))) {
        last--;
    }

    return text.substr(first, last - first);
}
}  // namespace
// namespace

bool ChatService::normalize(std::string& text) {
    text = trim(text);
    if (text.empty()) {
        return false;
    }
    if (text.size() > MAX_MESSAGE_LENGTH) {
        text.resize(MAX_MESSAGE_LENGTH);
    }
    return true;
}

std::optional<ChatService::ParsedMessage> ChatService::parse(const std::string& rawText) {
    std::string text = trim(rawText);
    if (text.empty()) {
        return std::nullopt;
    }

    if (text.front() != '@') {
        normalize(text);
        return ParsedMessage{false, {}, std::move(text)};
    }

    const std::size_t separator = text.find_first_of(" \t\n\r");
    if (separator == std::string::npos) {
        return std::nullopt;
    }

    std::string target = text.substr(1, separator - 1);
    std::string body = text.substr(separator + 1);
    if (target.empty() || !normalize(body)) {
        return std::nullopt;
    }

    return ParsedMessage{true, std::move(target), std::move(body)};
}

bool ChatService::addBroadcast(uint16_t senderId, const std::string& senderName,
                               const std::string& text) {
    std::string body = text;
    if (!normalize(body)) {
        return false;
    }

    pending.push_back(
            PendingChat{ChatDTO{senderId, senderName, std::move(body), false}, std::nullopt});
    return true;
}

bool ChatService::addPrivate(uint16_t senderId, const std::string& senderName, uint16_t recipientId,
                             const std::string& text) {
    std::string body = text;
    // Los mensajes de NPC/sistema (id 0) los arma el servidor y no se recortan: un catálogo
    // completo supera los 200 caracteres de un mensaje de jugador.
    if (senderId == 0) {
        if (body.empty()) {
            return false;
        }
    } else if (!normalize(body)) {
        return false;
    }

    pending.push_back(
            PendingChat{ChatDTO{senderId, senderName, std::move(body), true}, recipientId});
    return true;
}

std::vector<PendingChat> ChatService::takePending() {
    std::vector<PendingChat> messages;
    messages.swap(pending);
    return messages;
}

void ChatService::remapPlayerId(uint16_t oldId, uint16_t newId) {
    if (oldId == newId)
        return;

    for (auto& message: pending) {
        if (message.dto.senderId == oldId) {
            message.dto.senderId = newId;
        }
        if (message.recipientId.has_value() && *message.recipientId == oldId) {
            message.recipientId = newId;
        }
    }
}

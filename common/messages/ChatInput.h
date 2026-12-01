#ifndef CHAT_INPUT_H
#define CHAT_INPUT_H
#pragma once

#include <cstdint>
#include <string>

// Parseo del texto que escribe el usuario. No depende de Qt para que la decisión sea
// testeable y la UI solo tenga que ejecutar la acción resultante. Las reglas son las
// del protocolo actual: "/" comando, "@nombre mensaje" privado y el resto broadcast.
struct ChatInput {
    enum class Kind : uint8_t { Command, Private, Broadcast, Invalid };

    Kind kind = Kind::Invalid;
    std::string text;
    std::string recipient;

    static ChatInput parse(const std::string& raw) {
        ChatInput result;
        if (raw.rfind("/", 0) == 0) {
            result.kind = Kind::Command;
            result.text = raw;
        } else if (raw.rfind("@", 0) == 0) {
            const auto space = raw.find(' ');
            if (space != std::string::npos) {
                result.kind = Kind::Private;
                result.recipient = raw.substr(1, space - 1);
                result.text = raw.substr(space + 1);
            }
        } else {
            result.kind = Kind::Broadcast;
            result.text = raw;
        }
        return result;
    }
};

#endif  // CHAT_INPUT_H

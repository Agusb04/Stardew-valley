#ifndef COMMANDFACTORYBASE_H
#define COMMANDFACTORYBASE_H
#include <functional>
#include <memory>
#include <unordered_map>

#include "../protocolo/protocol.h"

template <typename TCommand, typename TOperation>
class CommandFactoryBase {
protected:
    using CreatorFunc = std::function<std::unique_ptr<TCommand>(uint16_t, Protocolo&)>;
    std::unordered_map<TOperation, CreatorFunc> commands;

public:
    std::unique_ptr<TCommand> getCommand(uint16_t clientId, Protocolo& protocol) const {
        uint8_t op_byte = protocol.recibir_byte();
        TOperation op = static_cast<TOperation>(op_byte);
        auto it = commands.find(op);
        if (it != commands.end()) {
            return it->second(clientId, protocol);
        }
        return nullptr;
    }

    virtual ~CommandFactoryBase() = default;
};


#endif
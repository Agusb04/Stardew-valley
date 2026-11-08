#ifndef COMMANDFACTORYBASE_H
#define COMMANDFACTORYBASE_H
#include <functional>
#include <memory>
#include <unordered_map>

#include "common/protocolo/protocol.h"

template <typename TCommand, typename TOperation>
class CommandFactoryBase {
protected:
    using CreatorFunc = std::function<std::unique_ptr<TCommand>(uint16_t, Protocol&)>;
    std::unordered_map<TOperation, CreatorFunc> commands;

public:
    std::unique_ptr<TCommand> createCommand(uint16_t clientId, TOperation op,
                                            Protocol& protocol) const {
        auto it = commands.find(op);
        if (it != commands.end()) {
            return it->second(clientId, protocol);
        }
        return nullptr;
    }

    std::unique_ptr<TCommand> getCommand(uint16_t clientId, Protocol& protocol) const {
        uint8_t op_byte = protocol.receiveByte();
        return createCommand(clientId, static_cast<TOperation>(op_byte), protocol);
    }

    virtual ~CommandFactoryBase() = default;
};


#endif

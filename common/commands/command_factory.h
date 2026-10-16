#ifndef COMMAND_FACTORY_H
#define COMMAND_FACTORY_H
#include <functional>
#include <memory>
#include <unordered_map>

#include "../protocolo/protocol.h"

#include "command.h"
#include "operation.h"
class CommandFactory {
private:
    using CreatorFunc = std::function<std::unique_ptr<Command>(uint16_t, Protocolo&)>;
    std::unordered_map<Operation, CreatorFunc> commands;

    // Acá se definen las funciones creadoras para cada operación, se agrega por cada comando del
    // juego.
    static std::unique_ptr<Command> createMoveCommand(uint16_t client_id, Protocolo& protocol);

public:
    CommandFactory();
    ~CommandFactory() = default;
    std::unique_ptr<Command> getCommand(uint16_t client_id, Protocolo& protocol) const;
};

#endif
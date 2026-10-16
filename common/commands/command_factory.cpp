#include "command_factory.h"

#include "movement/move_command.h"

CommandFactory::CommandFactory() {
    // Se agregan las funciones creadoras para cada operación, se agrega por cada comando del juego.
    this->commands[Operation::MOVE] = &CommandFactory::createMoveCommand;
}

std::unique_ptr<Command> CommandFactory::createMoveCommand(uint16_t client_id,
                                                           Protocolo& protocol) {
    uint8_t direccion = protocol.recibir_byte();
    return std::make_unique<MoveCommand>(client_id, direccion);
}
std::unique_ptr<Command> CommandFactory::getCommand(uint16_t client_id, Protocolo& protocol) const {
    uint8_t op_byte = protocol.recibir_byte();
    Operation op = static_cast<Operation>(op_byte);
    auto it = this->commands.find(op);
    if (it != this->commands.end()) {
        return it->second(client_id, protocol);
    }

    return nullptr;
}
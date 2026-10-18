#include "GameCommandFactory.h"

#include "movement/MoveCommand.h"

GameCommandFactory::GameCommandFactory() {
    // Se agregan las funciones creadoras para cada operación, se agrega por cada comando del juego.
    this->GameCommands[GameOperation::MOVE] = &GameCommandFactory::createMoveCommand;
}

std::unique_ptr<GameCommand> GameCommandFactory::createMoveCommand(uint16_t client_id,
                                                                   Protocolo& protocol) {
    uint8_t direccion = protocol.recibir_byte();
    return std::make_unique<MoveCommand>(client_id, direccion);
}
std::unique_ptr<GameCommand> GameCommandFactory::getCommand(uint16_t client_id,
                                                            Protocolo& protocol) const {
    uint8_t op_byte = protocol.recibir_byte();
    GameOperation op = static_cast<GameOperation>(op_byte);
    auto it = this->GameCommands.find(op);
    if (it != this->GameCommands.end()) {
        return it->second(client_id, protocol);
    }

    return nullptr;
}

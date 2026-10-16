#ifndef MOVE_COMMAND_H_
#define MOVE_COMMAND_H_
#include "command.h"
class MoveCommand: public Command {
private:
    uint8_t direction;

public:
    MoveCommand(uint16_t client_id, uint8_t direccion);
};
#endif

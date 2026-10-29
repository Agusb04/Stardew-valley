#ifndef COMMAND_H
#define COMMAND_H

#include <cstdint>

class GameWorld;

class GameCommand {
protected:
    uint16_t clientId;

public:
    explicit GameCommand(uint16_t clientId): clientId(clientId) {}

    uint16_t getClientId() const { return clientId; }

    virtual void execute(GameWorld& world) = 0;
    virtual ~GameCommand() = default;
};

#endif

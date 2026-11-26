#ifndef RESPAWN_COMMAND_H
#define RESPAWN_COMMAND_H
#pragma once

#include "../GameCommand.h"

// Reaparece al jugador inconsciente. En multijugador el servidor lo rechaza y espera al cambio
// de día; en singleplayer lo devuelve a la cama con la mitad de vida y energía.
class RespawnCommand: public GameCommand {
public:
    explicit RespawnCommand(uint16_t clientId): GameCommand(clientId) {}

    void execute(GameWorld& world) override;
};

#endif  // RESPAWN_COMMAND_H

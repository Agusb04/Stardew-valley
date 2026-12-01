#pragma once

#include "server/contracts/persistence/SaveData.h"

class GameWorld;

// Serialización del estado del mundo. GameWorld delega acá para no mezclar el
// formato de guardado con la simulación.
class WorldPersistenceService {
public:
    static SaveData capture(const GameWorld& world);
    static void restore(GameWorld& world, const SaveData& save);
};

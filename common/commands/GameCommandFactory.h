#ifndef COMMAND_FACTORY_H
#define COMMAND_FACTORY_H
#include <functional>
#include <memory>
#include <unordered_map>

#include "../protocolo/protocol.h"

#include "GameCommand.h"
#include "GameOperation.h"
class GameCommandFactory {
private:
    using CreatorFunc = std::function<std::unique_ptr<GameCommand>(uint16_t, Protocolo&)>;
    std::unordered_map<GameOperation, CreatorFunc> GameCommands;

    // Acá se definen las funciones creadoras para cada operación, se agrega por cada comando del
    // juego.
    static std::unique_ptr<GameCommand> createMoveCommand(uint16_t clientId, Protocolo& protocol);

public:
    GameCommandFactory();
    ~GameCommandFactory() = default;
    std::unique_ptr<GameCommand> getCommand(uint16_t clientId, Protocolo& protocol) const;
};

#endif

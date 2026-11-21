#pragma once

#include <memory>
#include <utility>
#include <vector>

#include "editor/controller/Command.h"

// Un comando que agrupa varios comandos y se comporta como uno solo.
//
// Sirve para las "pasadas" del mouse: cuando el usuario arrastra pintando por varias celdas, cada
// celda es un comando, pero para deshacer se quiere volver atrás TODA la pasada de una vez. Este
// comando junta todos los de la pasada: deshacerlo deshace cada uno, en orden inverso.
//
// Todos los comandos del grupo tienen que ser de la misma zona (en una pasada del mouse siempre
// lo son, porque se arrastra dentro de una sola zona).
class CompositeCommand: public Command {
public:
    explicit CompositeCommand(std::vector<std::unique_ptr<Command>> commands):
            commands(std::move(commands)) {}

    // Hace todos, en el orden en que se hicieron.
    void apply(WorldMap& map) override;

    // Deshace todos, del último al primero (si no, un cambio podría deshacerse sobre algo que
    // todavía no volvió a su estado anterior).
    void revert(WorldMap& map) override;

    ZoneId zoneId() const override { return commands.front()->zoneId(); }

private:
    std::vector<std::unique_ptr<Command>> commands;
};

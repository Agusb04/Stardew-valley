#ifndef COMMAND_H
#define COMMAND_H
class GameWorld;
class GameCommand {
public:
    virtual void execute(GameWorld& world) = 0;
    virtual ~GameCommand() = default;
};
#endif

#ifndef LOBBY_COMMAND_H
#define LOBBY_COMMAND_H
class Lobby;
class LobbyCommand {
public:
    virtual void execute(Lobby& lobby) = 0;
    virtual ~LobbyCommand() = default;
};
#endif

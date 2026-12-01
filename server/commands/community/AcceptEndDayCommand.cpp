#include "AcceptEndDayCommand.h"

#include "server/model/gameWorld.h"

void AcceptEndDayCommand::execute(GameWorld& world) { world.acceptEndDay(clientId); }

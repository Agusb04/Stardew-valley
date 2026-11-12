#ifndef DAY_END_MESSAGES_H
#define DAY_END_MESSAGES_H

#include <cstdint>

#include "OutGoingMessages.h"

class EndDayOkMessage final: public OutGoingMessage {
public:
    void send(ServerProtocol& protocol) const override { protocol.sendEndDayOk(); }
};

class DayEndedMessage final: public OutGoingMessage {
private:
    uint16_t dayNumber;

public:
    explicit DayEndedMessage(uint16_t dayNumber): dayNumber(dayNumber) {}

    void send(ServerProtocol& protocol) const override { protocol.sendDayEnded(dayNumber); }
};

#endif  // DAY_END_MESSAGES_H

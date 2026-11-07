#ifndef GIFT_RESULT_MESSAGE_H
#define GIFT_RESULT_MESSAGE_H

#include <utility>

#include "OutGoingMessages.h"
#include "common/messages/GiftDTO.h"

class GiftResultMessage final: public OutGoingMessage {
private:
    GiftResultDTO result;

public:
    explicit GiftResultMessage(GiftResultDTO result): result(std::move(result)) {}

    void send(ServerProtocol& protocol) const override { protocol.sendGiftResult(result); }
};

#endif  // GIFT_RESULT_MESSAGE_H

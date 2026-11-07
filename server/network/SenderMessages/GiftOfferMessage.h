#ifndef GIFT_OFFER_MESSAGE_H
#define GIFT_OFFER_MESSAGE_H

#include <utility>

#include "OutGoingMessages.h"
#include "common/messages/GiftDTO.h"

class GiftOfferMessage final: public OutGoingMessage {
private:
    GiftOfferDTO offer;

public:
    explicit GiftOfferMessage(GiftOfferDTO offer): offer(std::move(offer)) {}

    void send(ServerProtocol& protocol) const override { protocol.sendGiftOffer(offer); }
};

#endif  // GIFT_OFFER_MESSAGE_H

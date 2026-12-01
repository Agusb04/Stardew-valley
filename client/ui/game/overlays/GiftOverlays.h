#ifndef GIFT_OVERLAYS_H
#define GIFT_OVERLAYS_H

#include <cstdint>

#include "common/messages/GiftDTO.h"
#include "ui/game/overlays/GamePopup.h"

class QLabel;
class QSpinBox;

// Quien regala elige la cantidad antes de enviar la propuesta.
class GiftComposeDialog: public GamePopup {
    Q_OBJECT
public:
    explicit GiftComposeDialog(QWidget* parent = nullptr);
    void begin(uint16_t recipientId, const QString& recipientName, uint8_t slot, uint16_t itemId,
               uint8_t maxQuantity);

signals:
    void confirmed(uint16_t recipientId, uint8_t slot, uint8_t quantity);
    void cancelled();

private:
    uint16_t recipientId_ = 0;
    uint8_t slot_ = 0;
    QLabel* icon_ = nullptr;
    QLabel* detail_ = nullptr;
    QSpinBox* quantity_ = nullptr;
};

// Propuesta de regalo con Aceptar / Rechazar.
class GiftDialog: public GamePopup {
    Q_OBJECT
public:
    explicit GiftDialog(QWidget* parent = nullptr);
    void setOffer(const GiftOfferDTO& offer);

signals:
    void answered(uint32_t giftId, bool accept);

private:
    uint32_t currentId = 0;
    QLabel* icon_ = nullptr;
};

#endif  // GIFT_OVERLAYS_H

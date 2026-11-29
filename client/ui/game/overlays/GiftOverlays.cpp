#include "GiftOverlays.h"

#include <algorithm>

#include "render/sprites/ItemIcon.h"
#include "ui/widgets/UiTheme.h"

GiftComposeDialog::GiftComposeDialog(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Regalar");
    setPopupTitle("Regalar ítem");
    messageLabel->setVisible(false);

    auto* preview = new QHBoxLayout();
    icon_ = new QLabel(this);
    icon_->setFixedSize(56, 56);
    icon_->setAlignment(Qt::AlignCenter);
    detail_ = new QLabel(this);
    preview->addWidget(icon_);
    preview->addWidget(detail_, 1);
    content->addLayout(preview);

    auto* amount = new QHBoxLayout();
    amount->addWidget(new QLabel("Cantidad:", this));
    quantity_ = new QSpinBox(this);
    UiTheme::applyField(quantity_);
    amount->addWidget(quantity_, 1);
    content->addLayout(amount);

    auto* buttons = new QHBoxLayout();
    auto* send = new QPushButton("Regalar", this);
    UiTheme::applyButton(send);
    auto* cancel = new QPushButton("Cancelar", this);
    UiTheme::applyButton(cancel);
    buttons->addWidget(send);
    buttons->addWidget(cancel);
    content->addLayout(buttons);
    connect(send, &QPushButton::clicked, this, [this]() {
        emit confirmed(recipientId_, slot_, static_cast<uint8_t>(quantity_->value()));
    });
    connect(cancel, &QPushButton::clicked, this, &GiftComposeDialog::cancelled);
    resize(520, 360);
}

void GiftComposeDialog::begin(uint16_t recipientId, const QString& recipientName, uint8_t slot,
                              uint16_t itemId, uint8_t maxQuantity) {
    recipientId_ = recipientId;
    slot_ = slot;
    quantity_->setRange(1, std::max<uint8_t>(1, maxQuantity));
    quantity_->setValue(maxQuantity);
    icon_->setPixmap(
            ItemIcon::get(itemId).scaled(48, 48, Qt::KeepAspectRatio, Qt::FastTransformation));
    detail_->setText(QString("<b>%1</b><br>Slot %2 — hay %3 unidades")
                             .arg(recipientName)
                             .arg(slot + 1)
                             .arg(maxQuantity));
}

GiftDialog::GiftDialog(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Regalo");
    setPopupTitle("Nuevo regalo");
    icon_ = new QLabel(this);
    icon_->setFixedSize(56, 56);
    icon_->setAlignment(Qt::AlignCenter);
    content->addWidget(icon_, 0, Qt::AlignCenter);
    auto* buttons = new QHBoxLayout();
    auto* accept = new QPushButton("Aceptar", this);
    UiTheme::applyButton(accept);
    auto* reject = new QPushButton("Rechazar", this);
    UiTheme::applyButton(reject);
    buttons->addWidget(accept);
    buttons->addWidget(reject);
    content->addLayout(buttons);
    connect(accept, &QPushButton::clicked, this, [this]() { emit answered(currentId, true); });
    connect(reject, &QPushButton::clicked, this, [this]() { emit answered(currentId, false); });
    resize(480, 300);
}

void GiftDialog::setOffer(const GiftOfferDTO& offer) {
    currentId = offer.giftId;
    icon_->setPixmap(ItemIcon::get(offer.itemId)
                             .scaled(48, 48, Qt::KeepAspectRatio, Qt::FastTransformation));
    messageLabel->setText(QString("%1 te quiere regalar x%2")
                                  .arg(QString::fromStdString(offer.senderName))
                                  .arg(offer.quantity));
}

#include "ui/controllers/OverlayController.h"

#include <QPoint>
#include <QString>
#include <QWidget>
#include <vector>

#include "client/game/ClientState.h"
#include "common/constants/model/NotificationType.h"
#include "common/messages/ChatDTO.h"
#include "common/messages/GiftDTO.h"
#include "common/notifications/Notification.h"
#include "ui/widgets/GiftToast.h"
#include "ui/widgets/UiToast.h"

OverlayController::OverlayController(QWidget* host, ClientState& state, QObject* parent):
        QObject(parent), host_(host), state_(state) {
    chat_ = new ChatOverlay(host);
    chest_ = new ChestOverlay(host);
    merchantShop_ = new MerchantShopOverlay(host);
    menu_ = new MenuOverlay(host);
    map_ = new MapOverlay(host);
    community_ = new CommunityOverlay(host);
    giftCompose_ = new GiftComposeDialog(host);
    giftDialog_ = new GiftDialog(host);
    endDay_ = new EndDayOverlay(host);
    sleep_ = new SleepOverlay(host);
    cheatPanel_ = new CheatPanel(host);
}

void OverlayController::open(QWidget* overlay) {
    if (overlay == nullptr || host_ == nullptr) {
        return;
    }
    hideAll();
    const QPoint local = overlay == chat_ ? QPoint(8, host_->height() - overlay->height() - 48) :
                                            QPoint((host_->width() - overlay->width()) / 2,
                                                   (host_->height() - overlay->height()) / 2);
    overlay->move(host_->mapToGlobal(local));
    overlay->show();
    overlay->raise();
    open_.push_back(overlay);
}

void OverlayController::hideAll() {
    for (QWidget* overlay: open_) {
        overlay->hide();
    }
    open_.clear();
    if (host_ != nullptr) {
        // Sin esto queda la imagen del popup anterior hasta el siguiente repintado.
        host_->update();
    }
}

void OverlayController::closeTop() {
    if (open_.empty()) {
        return;
    }
    hideAll();
}

void OverlayController::repositionTop() const {
    if (open_.empty() || host_ == nullptr) {
        return;
    }
    QWidget* top = open_.back();
    top->move(host_->mapToGlobal(
            QPoint((host_->width() - top->width()) / 2, (host_->height() - top->height()) / 2)));
    top->raise();
}

bool OverlayController::isTop(const QWidget* overlay) const {
    return !open_.empty() && open_.back() == overlay;
}

void OverlayController::presentChat(const ChatDTO& chat) {
    chat_->append(chat);
    merchantShop_->handleChat(chat);
    // Los resultados de donaciones del centro comunitario se muestran también como toast,
    // para que el jugador tenga feedback inmediato aunque el chat esté cerrado.
    if (QString::fromStdString(chat.senderName) == QStringLiteral("Centro comunitario")) {
        UiToast::showMessage(host_, QString::fromStdString(chat.text), toastSequence_++);
    }
}

void OverlayController::presentGiftOffer(const GiftOfferDTO& offer) {
    giftDialog_->setOffer(offer);
}

void OverlayController::presentGiftResult(const GiftResultDTO& result) {
    GiftToast::show(host_, result, toastSequence_++);
}

void OverlayController::showEndDay(uint16_t dayNumber) { endDay_->showDayEnd(dayNumber); }

void OverlayController::showNotifications(const std::vector<Notification>& notifications) {
    state_.applyNotifications(notifications);
    if (host_ == nullptr || !host_->isVisible()) {
        return;
    }
    for (const Notification& notification: notifications) {
        QString text;
        switch (notification.type) {
            case NotificationType::WATER_NEEDED:
                text = "Un cultivo necesita agua";
                break;
            case NotificationType::MILK_READY:
                text = "Una vaca está lista para ordeñar";
                break;
            case NotificationType::EGGS_READY:
                text = "Hay huevos listos para recoger";
                break;
            case NotificationType::CROPS_READY:
                text = "Un cultivo está listo para cosechar";
                break;
            case NotificationType::BLOOD:
                break;  // se dibuja en el suelo, no va en un toast
        }
        if (text.isEmpty()) {
            continue;
        }
        UiToast::showMessage(host_, text, toastSequence_++);
    }
}

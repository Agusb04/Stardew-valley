#include "OverlayController.h"

#include <QPoint>
#include <QWidget>

OverlayController::OverlayController(QWidget* host, QObject* parent): QObject(parent), host_(host) {
    chat_ = new ChatOverlay(host);
    chestShop_ = new ChestShopOverlay(host);
    chest_ = new ChestOverlay(host);
    merchantShop_ = new MerchantShopOverlay(host);
    menu_ = new MenuOverlay(host);
    map_ = new MapOverlay(host);
    community_ = new CommunityOverlay(host);
    giftCompose_ = new GiftComposeDialog(host);
    giftDialog_ = new GiftDialog(host);
    endDay_ = new EndDayOverlay(host);
    sleep_ = new SleepOverlay(host);
    death_ = new DeathOverlay(host);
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

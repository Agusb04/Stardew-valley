#ifndef OVERLAY_CONTROLLER_H
#define OVERLAY_CONTROLLER_H
#pragma once

#include <QObject>
#include <vector>

#include "ui/game/overlays/GameOverlays.h"

class ClientState;
struct ChatDTO;
struct GiftOfferDTO;
struct GiftResultDTO;
struct Notification;
class QWidget;

// Dueño de los popups de la partida y de la pila de los visibles.
class OverlayController: public QObject {
    Q_OBJECT

public:
    explicit OverlayController(QWidget* host, ClientState& state, QObject* parent = nullptr);

    ChatOverlay* chat() const { return chat_; }
    ChestOverlay* chest() const { return chest_; }
    MerchantShopOverlay* merchantShop() const { return merchantShop_; }
    MenuOverlay* menu() const { return menu_; }
    MapOverlay* map() const { return map_; }
    CommunityOverlay* community() const { return community_; }
    GiftComposeDialog* giftCompose() const { return giftCompose_; }
    GiftDialog* giftDialog() const { return giftDialog_; }
    EndDayOverlay* endDay() const { return endDay_; }
    SleepOverlay* sleep() const { return sleep_; }
    CheatPanel* cheatPanel() const { return cheatPanel_; }

    void open(QWidget* overlay);
    void hideAll();
    void closeTop();
    void repositionTop() const;

    bool hasOpen() const { return !open_.empty(); }

    void presentChat(const ChatDTO& chat);
    void presentGiftOffer(const GiftOfferDTO& offer);
    void presentGiftResult(const GiftResultDTO& result);
    void showEndDay(uint16_t dayNumber);
    void showNotifications(const std::vector<Notification>& notifications);

private:
    QWidget* host_ = nullptr;
    ClientState& state_;
    int toastSequence_ = 0;
    std::vector<QWidget*> open_;

    ChatOverlay* chat_ = nullptr;
    ChestOverlay* chest_ = nullptr;
    MerchantShopOverlay* merchantShop_ = nullptr;
    MenuOverlay* menu_ = nullptr;
    MapOverlay* map_ = nullptr;
    CommunityOverlay* community_ = nullptr;
    GiftComposeDialog* giftCompose_ = nullptr;
    GiftDialog* giftDialog_ = nullptr;
    EndDayOverlay* endDay_ = nullptr;
    SleepOverlay* sleep_ = nullptr;
    CheatPanel* cheatPanel_ = nullptr;
};

#endif  // OVERLAY_CONTROLLER_H

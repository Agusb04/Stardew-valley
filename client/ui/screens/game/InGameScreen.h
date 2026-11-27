#ifndef IN_GAME_SCREEN_H
#define IN_GAME_SCREEN_H

#include <QLabel>
#include <QList>
#include <QPoint>
#include <QPushButton>
#include <QResizeEvent>
#include <QTimer>
#include <QVector>
#include <optional>
#include <utility>
#include <vector>

#include "GameOverlays.h"
#include "GameView.h"
#include "client/game/ClientState.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/constants/model/Direction.h"
#include "common/messages/ChatDTO.h"
#include "common/messages/GiftDTO.h"
#include "common/snapshots/Snapshot.h"
#include "ui/screens/BaseScreen.h"
class WoodPanel;

class InGameScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit InGameScreen(QWidget* parent = nullptr);

    void setStatus(const QString& text);
    void showNotifications(const std::vector<Notification>& notifications);
    void showChat(const ChatDTO& chat);
    void showGiftOffer(const GiftOfferDTO& offer);
    void showGiftResult(const GiftResultDTO& result);
    void showEndDayOk();
    void showDayEnded(uint16_t dayNumber);
    void updateSnapshot(const Snapshot& snapshot);
    void setOwnPlayerId(std::optional<uint16_t> id);
    void setGameInfo(const QString& inviteCode, bool multiplayer, bool owner);
    void setAudioVolumes(int soundVolume, int musicVolume);
    // Olvida la partida actual (al salir al lobby).
    void reset();
    void onEnter() override;
    void onExit() override;

signals:
    void moveRequested(uint8_t direction, bool running);
    void selectSlotRequested(uint8_t slot);
    void dropRequested(uint8_t slot, uint8_t quantity);
    void toolRequested(uint8_t toolId, uint8_t direction);
    void attackRequested(uint8_t direction);
    void harvestRequested(uint8_t direction);
    void collectRequested(uint8_t direction);
    void plantRequested(uint8_t cropId, uint8_t direction);
    void decorationRequested(uint8_t slot, uint16_t x, uint16_t y);
    void npcRequested(uint8_t poi);
    void treasureRequested(uint16_t chestId);
    void chestRequested(uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot, uint8_t quantity,
                        uint8_t action);
    void cheatRequested(uint8_t code, uint8_t bundle, int32_t amount);
    void chatSubmitted(const QString& text);
    void convertRequested(uint8_t maxPlayers);
    void exitRequested();
    void volumesChanged(int sound, int music);
    void fullscreenToggled(bool enabled);
    void donateRequested(uint8_t bundle, uint8_t slot, uint8_t quantity);
    void moneyRequested(uint32_t amount);
    void giftRequested(uint16_t recipientId, uint8_t slot, uint8_t quantity);
    void giftAnswered(uint32_t giftId, bool accept);
    void endDayAccepted();
    void sleepRequested(bool sleeping);
    void leaveRequested();
    void gameWon();
    void respawnRequested();

protected:
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onEndDayAccepted();
    void onTileHovered(uint16_t x, uint16_t y);
    void onTileClicked(uint16_t x, uint16_t y, Qt::MouseButton button);
    void onSlotScrolled(int delta);

private:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void sendMovement();
    void useSelectedTool(Direction direction);
    void useSelectedToolAt(uint16_t x, uint16_t y);
    void interactAt(uint16_t x, uint16_t y);
    Direction currentDirection() const;
    void openOverlay(QWidget* overlay);
    void hideAllOverlays();
    void closeTopOverlay();
    void openChestShop();
    void openChest(uint16_t chestId);
    void openMerchantShop(uint8_t poi);

    QLabel* statusLabel = nullptr;
    GameView* gameView = nullptr;
    WoodPanel* hotbarPanel = nullptr;

    // HUD
    QLabel* dayLabel = nullptr;
    QLabel* goldLabel = nullptr;
    QLabel* energyLabel = nullptr;
    QLabel* healthLabel = nullptr;
    QLabel* slotLabel = nullptr;
    QLabel* nameLabel = nullptr;
    QPushButton* leaveButton = nullptr;
    QVector<QLabel*> hotbarSlots;

    // Estado
    ClientState state_;
    std::optional<std::pair<uint16_t, uint16_t>> hoveredTile_;
    std::optional<QPoint> dragOrigin_;
    std::optional<std::pair<uint8_t, uint8_t>> lastZone_;
    // El mismo overlay se usa para confirmar el fin del día y para avisar que ya pasó. Solo el
    // primero debe mandar EndDayOk al servidor.
    bool endDayNeedsConfirmation_ = false;
    // Orden de pulsación: gana la dirección apretada más recientemente, no un orden fijo.
    QList<int> pressedKeys;
    QTimer* moveTimer = nullptr;
    int toastSequence_ = 0;
    QString lastHotbarKey_;
    std::optional<CharacterAppearance> lastAppearance_;
    bool victoryAnnounced_ = false;

    // Overlays
    ChatOverlay* chatOverlay = nullptr;
    ChestShopOverlay* chestShop = nullptr;
    ChestOverlay* chestOverlay = nullptr;
    MerchantShopOverlay* merchantShop = nullptr;
    MenuOverlay* menuOverlay = nullptr;
    MapOverlay* mapOverlay = nullptr;
    CommunityOverlay* communityOverlay = nullptr;
    GiftComposeDialog* giftCompose = nullptr;
    GiftDialog* giftDialog = nullptr;
    EndDayOverlay* endDayOverlay = nullptr;
    SleepOverlay* sleepOverlay = nullptr;
    DeathOverlay* deathOverlay = nullptr;
    QWidget* deathDim = nullptr;
    CheatPanel* cheatPanel = nullptr;
    std::vector<QWidget*> openOverlays_;
};

#endif  // IN_GAME_SCREEN_H

#ifndef IN_GAME_SCREEN_H
#define IN_GAME_SCREEN_H

#include <QLabel>
#include <QList>
#include <QPushButton>
#include <QResizeEvent>
#include <QTimer>
#include <optional>
#include <utility>
#include <vector>

#include "client/game/ClientState.h"
#include "client/game/GameIntents.h"
#include "client/game/InteractionResolver.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/constants/model/Direction.h"
#include "common/messages/ChatDTO.h"
#include "common/messages/GiftDTO.h"
#include "common/snapshots/Snapshot.h"
#include "ui/game/GameView.h"
#include "ui/screens/BaseScreen.h"

class HotbarWidget;
class OverlayController;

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
    void worldCommand(const WorldCommand& command);
    void inventoryCommand(const InventoryCommand& command);
    void socialCommand(const SocialCommand& command);

    void exitRequested();
    void fullscreenToggled(bool enabled);
    void leaveRequested();
    void gameWon();

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onEndDayAccepted();
    void onTileHovered(uint16_t x, uint16_t y);
    void onTileClicked(uint16_t x, uint16_t y, Qt::MouseButton button);
    void onSlotScrolled(int delta);

private:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void handleGameplayKey(QKeyEvent* event);
    void dispatchInteraction(const Interaction& action, uint16_t x, uint16_t y);
    void sendMovement();
    void useSelectedTool(Direction direction);
    void useSelectedToolAt(uint16_t x, uint16_t y);
    void interactAt(uint16_t x, uint16_t y);
    Direction currentDirection() const;
    void openOverlay(QWidget* overlay);
    void hideAllOverlays();
    void closeTopOverlay();
    void openChest(uint16_t chestId);
    void openMerchantShop(uint8_t poi);

    // Cablea todas las señales de GameView/Hotbar/Overlays. Se llama al final del constructor,
    // cuando todos los widgets ya existen.
    void wireSignals();

    // Partes de updateSnapshot, extraídas para que cada una tenga una sola responsabilidad.
    void refreshChestIfOpen(const Snapshot& current, const PlayerDTO* player);
    void refreshAppearanceIfChanged(const PlayerDTO* player);
    void handleSleepState(const Snapshot& current, const PlayerDTO* player);

    void handleZoneChange(const PlayerDTO* player);
    void refreshCommunityIfOpen(const Snapshot& current, const PlayerDTO* player);
    // Devuelve true si la partida terminó (para cortar el procesamiento del snapshot).
    bool handleVictory(const Snapshot& current);

    QLabel* statusLabel = nullptr;
    GameView* gameView = nullptr;
    HotbarWidget* hotbar = nullptr;

    // HUD
    QLabel* dayLabel = nullptr;
    QLabel* goldLabel = nullptr;
    QLabel* energyLabel = nullptr;
    QLabel* healthLabel = nullptr;
    QLabel* slotLabel = nullptr;
    QLabel* nameLabel = nullptr;
    QPushButton* leaveButton = nullptr;

    // Estado
    ClientState state_;
    std::optional<std::pair<uint16_t, uint16_t>> hoveredTile_;
    std::optional<std::pair<uint8_t, uint8_t>> lastZone_;
    // El mismo overlay se usa para confirmar el fin del día y para avisar que ya pasó. Solo el
    // primero debe mandar EndDayOk al servidor.
    bool endDayNeedsConfirmation_ = false;
    // Orden de pulsación: gana la dirección apretada más recientemente, no un orden fijo.
    QList<int> pressedKeys;
    QTimer* moveTimer = nullptr;
    std::optional<CharacterAppearance> lastAppearance_;
    bool victoryAnnounced_ = false;
    bool cheatsEnabled_ = true;

    // Popups: el controller es el dueño y administra la pila de visibles.
    OverlayController* overlays = nullptr;
};

#endif  // IN_GAME_SCREEN_H

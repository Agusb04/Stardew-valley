#ifndef IN_GAME_SCREEN_H
#define IN_GAME_SCREEN_H

#include <QLabel>
#include <QPushButton>
#include <QSet>
#include <QTimer>
#include <QVector>
#include <optional>
#include <utility>

#include "GameView.h"
#include "client/game/ClientState.h"
#include "common/constants/model/Direction.h"
#include "common/snapshots/Snapshot.h"
#include "ui/screens/BaseScreen.h"
class InGameScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit InGameScreen(QWidget* parent = nullptr);

    void setStatus(const QString& text);
    void updateSnapshot(const Snapshot& snapshot);
    void setOwnPlayerId(std::optional<uint16_t> id);
    // Olvida la partida actual (al salir al lobby).
    void reset();
    void onEnter() override;
    void onExit() override;

signals:
    void moveRequested(uint8_t direction, bool running);
    void selectSlotRequested(uint8_t slot);
    void toolRequested(uint8_t toolId, uint8_t direction);
    void attackRequested(uint8_t direction);
    void harvestRequested(uint8_t direction);
    void collectRequested(uint8_t direction);
    void plantRequested(uint8_t cropId, uint8_t direction);
    void decorationRequested(uint8_t slot, uint16_t x, uint16_t y);
    void npcRequested(uint8_t poi);
    void chestRequested(uint16_t chestId, uint8_t slot);
    void cheatRequested(uint8_t code, uint8_t bundle, int32_t amount);
    void leaveRequested();

private slots:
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

    QLabel* statusLabel = nullptr;
    GameView* gameView = nullptr;

    // HUD
    QLabel* dayLabel = nullptr;
    QLabel* goldLabel = nullptr;
    QLabel* energyLabel = nullptr;
    QLabel* slotLabel = nullptr;
    QLabel* nameLabel = nullptr;
    QPushButton* leaveButton = nullptr;
    QVector<QLabel*> hotbarSlots;

    // Estado
    ClientState state_;
    std::optional<std::pair<uint16_t, uint16_t>> hoveredTile_;
    QSet<int> pressedKeys;
    QTimer* moveTimer = nullptr;
};

#endif  // IN_GAME_SCREEN_H

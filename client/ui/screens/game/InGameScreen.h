#ifndef IN_GAME_SCREEN_H
#define IN_GAME_SCREEN_H

#include <QLabel>
#include <QPushButton>
#include <QSet>
#include <QTimer>
#include <QVector>
#include <optional>

#include "GameView.h"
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
    void moveRequested(uint8_t direction);
    void selectSlotRequested(uint8_t slot);
    void leaveRequested();

private:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void sendMovement();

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
    std::optional<uint16_t> ownPlayerId;
    QSet<int> pressedKeys;
    QTimer* moveTimer = nullptr;
};

#endif  // IN_GAME_SCREEN_H

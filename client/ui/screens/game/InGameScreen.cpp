#include "InGameScreen.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QVBoxLayout>
#include <algorithm>

#include "common/constants/model/Direction.h"

InGameScreen::InGameScreen(QWidget* parent):
        BaseScreen(parent), statusLabel(new QLabel(this)), gameView(new GameView(this)) {
    // --- HUD superior ---
    dayLabel = new QLabel("Día 1 — 06:00", this);
    goldLabel = new QLabel("Oro: 0", this);
    energyLabel = new QLabel("Energía: 0/0", this);
    slotLabel = new QLabel("Slot: 1", this);
    nameLabel = new QLabel("", this);
    leaveButton = new QPushButton("Salir", this);

    const QString hudStyle = "padding: 4px; color: white; background: #202020;";
    dayLabel->setStyleSheet(hudStyle);
    goldLabel->setStyleSheet(hudStyle);
    energyLabel->setStyleSheet(hudStyle);
    slotLabel->setStyleSheet(hudStyle);
    nameLabel->setStyleSheet(hudStyle);
    leaveButton->setStyleSheet("padding: 4px; color: white; background: #8B0000;");

    auto* hudLayout = new QHBoxLayout();
    hudLayout->setContentsMargins(4, 0, 4, 0);
    hudLayout->setSpacing(8);
    hudLayout->addWidget(dayLabel);
    hudLayout->addWidget(goldLabel);
    hudLayout->addWidget(energyLabel);
    hudLayout->addWidget(nameLabel);
    hudLayout->addStretch();
    hudLayout->addWidget(slotLabel);
    hudLayout->addWidget(leaveButton);

    // Layout principal: HUD arriba, GameView abajo
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addLayout(hudLayout);
    // Errores (mapa no encontrado, fallo de SDL...): solo se ve cuando hay un mensaje.
    statusLabel->setStyleSheet("padding: 4px; color: white; background: #8B0000;");
    statusLabel->setWordWrap(true);
    statusLabel->hide();
    mainLayout->addWidget(statusLabel);
    mainLayout->addWidget(gameView, 1);

    // Hotbar (9 slots)
    auto* hotbarLayout = new QHBoxLayout();
    hotbarLayout->setContentsMargins(4, 0, 4, 4);
    hotbarLayout->setSpacing(2);
    for (int i = 0; i < 9; ++i) {
        auto* slot = new QLabel(this);
        slot->setFixedSize(32, 32);
        slot->setStyleSheet("background: #333; border: 1px solid #555; color: white;");
        slot->setAlignment(Qt::AlignCenter);
        slot->setText(QString::number(i + 1));
        hotbarLayout->addWidget(slot);
        hotbarSlots.push_back(slot);
    }
    mainLayout->addLayout(hotbarLayout);

    // Timer de movimiento
    moveTimer = new QTimer(this);
    moveTimer->setInterval(50);
    connect(moveTimer, &QTimer::timeout, this, &InGameScreen::sendMovement);

    setFocusPolicy(Qt::StrongFocus);
    connect(gameView, &GameView::errorOccurred, this, &InGameScreen::setStatus);
    connect(leaveButton, &QPushButton::clicked, this, [this]() { emit leaveRequested(); });
}

void InGameScreen::setStatus(const QString& text) {
    statusLabel->setText(text);
    statusLabel->setVisible(!text.isEmpty());
}

void InGameScreen::reset() {
    gameView->reset();
    ownPlayerId.reset();
    setStatus(QString());
}

void InGameScreen::updateSnapshot(const Snapshot& snapshot) {
    gameView->setSnapshot(snapshot);

    if (!ownPlayerId)
        return;

    auto it = std::find_if(snapshot.players.begin(), snapshot.players.end(),
                           [this](const PlayerDTO& p) { return p.id == *ownPlayerId; });
    if (it != snapshot.players.end()) {
        const auto& p = *it;
        dayLabel->setText(QString("Día %1 — %2:%3")
                                  .arg(snapshot.dayNumber)
                                  .arg(snapshot.hour, 2, 10, QChar('0'))
                                  .arg(snapshot.minute, 2, 10, QChar('0')));
        goldLabel->setText(QString("Oro: %1").arg(p.gold));
        energyLabel->setText(QString("Energía: %1/%2").arg(p.energy).arg(p.maxEnergy));
        slotLabel->setText(QString("Slot: %1").arg(p.selectedSlot + 1));
        nameLabel->setText(QString::fromStdString(p.name));

        for (int i = 0; i < 9 && i < static_cast<int>(hotbarSlots.size()); ++i) {
            if (i == p.selectedSlot) {
                hotbarSlots[i]->setStyleSheet(
                        "background: #555; border: 2px solid #FFD700; color: white;");
            } else {
                hotbarSlots[i]->setStyleSheet(
                        "background: #333; border: 1px solid #555; color: white;");
            }
        }
    }
}

void InGameScreen::setOwnPlayerId(std::optional<uint16_t> id) {
    gameView->setOwnPlayerId(id);
    ownPlayerId = id;
}

void InGameScreen::onEnter() {
    gameView->start();
    moveTimer->start();
    setFocus();
    pressedKeys.clear();
}

void InGameScreen::onExit() {
    gameView->stop();
    moveTimer->stop();
    pressedKeys.clear();
}

void InGameScreen::keyPressEvent(QKeyEvent* event) {
    pressedKeys.insert(event->key());

    if (event->key() >= Qt::Key_1 && event->key() <= Qt::Key_9) {
        emit selectSlotRequested(static_cast<uint8_t>(event->key() - Qt::Key_1));
    }

    BaseScreen::keyPressEvent(event);
}

void InGameScreen::keyReleaseEvent(QKeyEvent* event) {
    pressedKeys.remove(event->key());
    BaseScreen::keyReleaseEvent(event);
}

void InGameScreen::sendMovement() {
    if (pressedKeys.contains(Qt::Key_W) || pressedKeys.contains(Qt::Key_Up)) {
        emit moveRequested(static_cast<uint8_t>(Direction::UP));
    } else if (pressedKeys.contains(Qt::Key_S) || pressedKeys.contains(Qt::Key_Down)) {
        emit moveRequested(static_cast<uint8_t>(Direction::DOWN));
    } else if (pressedKeys.contains(Qt::Key_A) || pressedKeys.contains(Qt::Key_Left)) {
        emit moveRequested(static_cast<uint8_t>(Direction::LEFT));
    } else if (pressedKeys.contains(Qt::Key_D) || pressedKeys.contains(Qt::Key_Right)) {
        emit moveRequested(static_cast<uint8_t>(Direction::RIGHT));
    }
}

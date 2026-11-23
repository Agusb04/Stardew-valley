#include "InGameScreen.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QVBoxLayout>
#include <utility>

#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/Tools.h"
#include "server/model/items/ItemId.h"

namespace {

std::optional<Tools> toolForItem(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::PICKAXE:
            return Tools::PICKAXE;
        case ItemId::WATERING_CAN:
            return Tools::WATERING_CAN;
        case ItemId::SHOVEL:
            return Tools::SHOVEL;
        case ItemId::SWORD:
            return Tools::SWORD;
        default:
            return std::nullopt;
    }
}

std::optional<uint8_t> cropForSeed(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::STRAWBERRY_SEED:
            return static_cast<uint8_t>(CropSpecies::STRAWBERRY);
        case ItemId::GREEN_ONION_SEED:
            return static_cast<uint8_t>(CropSpecies::GREEN_ONION);
        case ItemId::POTATO_SEED:
            return static_cast<uint8_t>(CropSpecies::POTATO);
        case ItemId::PUMPKIN_SEED:
            return static_cast<uint8_t>(CropSpecies::PUMPKIN);
        default:
            return std::nullopt;
    }
}

bool isDecoration(uint16_t itemId) { return itemId >= static_cast<uint16_t>(ItemId::CHEST); }

}  // namespace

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
    gameView->bindState(state_);
    connect(gameView, &GameView::tileHovered, this, &InGameScreen::onTileHovered);
    connect(gameView, &GameView::tileClicked, this, &InGameScreen::onTileClicked);
    connect(gameView, &GameView::slotScrolled, this, &InGameScreen::onSlotScrolled);
}

void InGameScreen::setStatus(const QString& text) {
    statusLabel->setText(text);
    statusLabel->setVisible(!text.isEmpty());
}

Direction InGameScreen::currentDirection() const {
    if (pressedKeys.contains(Qt::Key_W) || pressedKeys.contains(Qt::Key_Up)) {
        return Direction::UP;
    }
    if (pressedKeys.contains(Qt::Key_S) || pressedKeys.contains(Qt::Key_Down)) {
        return Direction::DOWN;
    }
    if (pressedKeys.contains(Qt::Key_A) || pressedKeys.contains(Qt::Key_Left)) {
        return Direction::LEFT;
    }
    if (pressedKeys.contains(Qt::Key_D) || pressedKeys.contains(Qt::Key_Right)) {
        return Direction::RIGHT;
    }
    const PlayerDTO* player = state_.ownPlayer();
    return player != nullptr ? static_cast<Direction>(player->direction) : Direction::DOWN;
}

void InGameScreen::useSelectedTool(Direction direction) {
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    const ItemDTO* item = state_.itemInSlot(player->selectedSlot);
    if (item == nullptr) {
        return;
    }
    if (static_cast<ItemId>(item->itemId) == ItemId::SWORD) {
        emit attackRequested(static_cast<uint8_t>(direction));
        return;
    }
    const auto tool = toolForItem(item->itemId);
    if (tool.has_value()) {
        emit toolRequested(static_cast<uint8_t>(*tool), static_cast<uint8_t>(direction));
    }
}

void InGameScreen::useSelectedToolAt(uint16_t x, uint16_t y) {
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    useSelectedTool(ClientState::directionTo(*player, x, y));
}

void InGameScreen::interactAt(uint16_t x, uint16_t y) {
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    const Direction direction = ClientState::directionTo(*player, x, y);
    const uint8_t dirByte = static_cast<uint8_t>(direction);

    if (const EntityDTO* entity = state_.entityAt(x, y); entity != nullptr) {
        switch (static_cast<EntityType>(entity->entityType)) {
            case EntityType::CROP:
                emit harvestRequested(dirByte);
                return;
            case EntityType::ANIMAL:
                emit collectRequested(dirByte);
                return;
            case EntityType::CHEST:
                emit chestRequested(entity->id, player->selectedSlot);
                return;
            case EntityType::ENEMY:
            case EntityType::ROCK:
            case EntityType::DECORATION:
                return;
        }
    }

    if (const GroundItemDTO* ground = state_.groundItemAt(x, y); ground != nullptr) {
        const ItemId id = static_cast<ItemId>(ground->item.itemId);
        if (id == ItemId::MILK || id == ItemId::EGG) {
            emit collectRequested(dirByte);
        }
        // El pickup de otros ítems del suelo queda en stand by.
        return;
    }

    if (const auto poi = gameView->npcPoiAt(x, y); poi.has_value()) {
        emit npcRequested(*poi);
        return;
    }

    const ItemDTO* item = state_.itemInSlot(player->selectedSlot);
    if (item == nullptr) {
        return;
    }
    if (const auto crop = cropForSeed(item->itemId); crop.has_value()) {
        emit plantRequested(*crop, dirByte);
    } else if (isDecoration(item->itemId)) {
        emit decorationRequested(player->selectedSlot, x, y);
    }
}

void InGameScreen::onTileHovered(uint16_t x, uint16_t y) { hoveredTile_ = std::make_pair(x, y); }

void InGameScreen::onTileClicked(uint16_t x, uint16_t y, Qt::MouseButton button) {
    if (button == Qt::LeftButton) {
        useSelectedToolAt(x, y);
    } else if (button == Qt::RightButton) {
        interactAt(x, y);
    }
}

void InGameScreen::onSlotScrolled(int delta) {
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    const int next = (static_cast<int>(player->selectedSlot) + delta + 9) % 9;
    emit selectSlotRequested(static_cast<uint8_t>(next));
}

void InGameScreen::reset() {
    state_.reset();
    hoveredTile_.reset();
    gameView->reset();
    setStatus(QString());
}

void InGameScreen::updateSnapshot(const Snapshot& snapshot) {
    state_.apply(snapshot);

    const Snapshot& current = state_.current();
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }

    dayLabel->setText(QString("Día %1 — %2:%3")
                              .arg(current.dayNumber)
                              .arg(current.hour, 2, 10, QChar('0'))
                              .arg(current.minute, 2, 10, QChar('0')));
    goldLabel->setText(QString("Oro: %1").arg(player->gold));
    energyLabel->setText(QString("Energía: %1/%2").arg(player->energy).arg(player->maxEnergy));
    slotLabel->setText(QString("Slot: %1").arg(player->selectedSlot + 1));
    nameLabel->setText(QString::fromStdString(player->name));

    for (int i = 0; i < 9 && i < static_cast<int>(hotbarSlots.size()); ++i) {
        if (i == player->selectedSlot) {
            hotbarSlots[i]->setStyleSheet(
                    "background: #555; border: 2px solid #FFD700; color: white;");
        } else {
            hotbarSlots[i]->setStyleSheet(
                    "background: #333; border: 1px solid #555; color: white;");
        }
    }
}

void InGameScreen::setOwnPlayerId(std::optional<uint16_t> id) { state_.setOwnPlayerId(id); }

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
    if (event->isAutoRepeat()) {
        BaseScreen::keyPressEvent(event);
        return;
    }

    if (event->key() >= Qt::Key_1 && event->key() <= Qt::Key_9) {
        emit selectSlotRequested(static_cast<uint8_t>(event->key() - Qt::Key_1));
    } else if (event->key() == Qt::Key_C) {
        useSelectedTool(currentDirection());
    } else if (event->key() == Qt::Key_X && hoveredTile_.has_value()) {
        interactAt(hoveredTile_->first, hoveredTile_->second);
    }

    BaseScreen::keyPressEvent(event);
}

void InGameScreen::keyReleaseEvent(QKeyEvent* event) {
    pressedKeys.remove(event->key());
    BaseScreen::keyReleaseEvent(event);
}

void InGameScreen::sendMovement() {
    const bool running = pressedKeys.contains(Qt::Key_Shift);
    if (pressedKeys.contains(Qt::Key_W) || pressedKeys.contains(Qt::Key_Up)) {
        emit moveRequested(static_cast<uint8_t>(Direction::UP), running);
    } else if (pressedKeys.contains(Qt::Key_S) || pressedKeys.contains(Qt::Key_Down)) {
        emit moveRequested(static_cast<uint8_t>(Direction::DOWN), running);
    } else if (pressedKeys.contains(Qt::Key_A) || pressedKeys.contains(Qt::Key_Left)) {
        emit moveRequested(static_cast<uint8_t>(Direction::LEFT), running);
    } else if (pressedKeys.contains(Qt::Key_D) || pressedKeys.contains(Qt::Key_Right)) {
        emit moveRequested(static_cast<uint8_t>(Direction::RIGHT), running);
    }
}

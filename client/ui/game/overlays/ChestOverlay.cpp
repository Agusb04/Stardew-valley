#include "ChestOverlay.h"

#include <QApplication>
#include <QDrag>
#include <QMimeData>
#include <algorithm>
#include <vector>

#include "render/sprites/DragPayload.h"
#include "render/sprites/HotbarIcon.h"
#include "render/sprites/ItemIcon.h"
#include "ui/widgets/QtCompat.h"
#include "ui/widgets/SpriteButton.h"
#include "ui/widgets/UiTheme.h"

ChestOverlay::ChestOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Cofre");
    setPopupTitle("Cofre de la granja");
    messageLabel->setVisible(false);

    auto* grid = new QGridLayout();
    grid->setSpacing(3);
    for (uint8_t slot = 0; slot < 30; ++slot) {
        auto* label = new QLabel(this);
        label->setFixedSize(32, 32);
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet(UiTheme::slotStyle());
        label->setAcceptDrops(true);
        label->installEventFilter(this);
        slots_.push_back(label);
        grid->addWidget(label, slot / 6, slot % 6);
    }
    content->addLayout(grid);

    content->addWidget(new QLabel("Inventario (soltá aquí para retirar):", this));
    auto* playerGrid = new QGridLayout();
    for (uint8_t slot = 0; slot < 9; ++slot) {
        auto* label = new QLabel(this);
        label->setFixedSize(32, 32);
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet(UiTheme::slotStyle());
        label->setAcceptDrops(true);
        label->installEventFilter(this);
        playerSlots_.push_back(label);
        playerGrid->addWidget(label, 0, slot);
    }
    content->addLayout(playerGrid);

    auto* buttons = new QHBoxLayout();
    auto* close = new QPushButton("Cerrar", this);
    UiTheme::applyButton(close);
    buttons->addWidget(close);
    content->addLayout(buttons);
    connect(close, &QPushButton::clicked, this, &ChestOverlay::closeRequested);
    resize(360, 340);
}

void ChestOverlay::begin(uint16_t chestIdValue, const std::vector<ItemDTO>& chestItems,
                         const std::vector<ItemDTO>& playerItems) {
    chestId_ = chestIdValue;
    refresh(chestItems, playerItems);
}

void ChestOverlay::refresh(const std::vector<ItemDTO>& chestItems,
                           const std::vector<ItemDTO>& playerItems) {
    chestItems_ = chestItems;
    playerItems_ = playerItems;
    refreshGrid();
    refreshPlayerGrid();
}

int ChestOverlay::labelSlot(const std::vector<QLabel*>& labels, QLabel* label) {
    if (label == nullptr) {
        return -1;
    }
    const auto it = std::find(labels.begin(), labels.end(), label);
    return it != labels.end() ? static_cast<int>(it - labels.begin()) : -1;
}

void ChestOverlay::refreshGrid() {
    for (std::size_t slot = 0; slot < slots_.size(); ++slot) {
        QLabel* label = slots_[slot];
        label->clear();
        const auto it = std::find_if(
                chestItems_.begin(), chestItems_.end(),
                [slot](const ItemDTO& item) { return item.slot == static_cast<uint8_t>(slot); });
        if (it != chestItems_.end()) {
            label->setPixmap(
                    HotbarIcon::withCount(ItemIcon::get(it->itemId), it->count, it->quality));
        }
    }
}

void ChestOverlay::refreshPlayerGrid() {
    for (std::size_t slot = 0; slot < playerSlots_.size(); ++slot) {
        QLabel* label = playerSlots_[slot];
        label->clear();
        const auto it = std::find_if(
                playerItems_.begin(), playerItems_.end(),
                [slot](const ItemDTO& item) { return item.slot == static_cast<uint8_t>(slot); });
        if (it != playerItems_.end()) {
            label->setPixmap(
                    HotbarIcon::withCount(ItemIcon::get(it->itemId), it->count, it->quality));
        }
    }
}

void ChestOverlay::dragEnterEvent(QDragEnterEvent* event) {
    const QMimeData* mime = event->mimeData();
    if (mime->hasFormat(DragPayload::playerSlotMime()) ||
        mime->hasFormat(DragPayload::chestSlotMime())) {
        event->acceptProposedAction();
    }
}

void ChestOverlay::dropEvent(QDropEvent* event) {
    handleDrop(event, qobject_cast<QLabel*>(childAt(dropEventPosition(*event))));
}

void ChestOverlay::handleDrop(QDropEvent* event, QLabel* target) {
    const QMimeData* mime = event->mimeData();
    const int chestSlot = labelSlot(slots_, target);
    const int playerSlot = labelSlot(playerSlots_, target);

    if (chestSlot >= 0) {
        const auto fromSlot = DragPayload::decodePlayerSlot(mime, DragPayload::HOTBAR_SLOTS);
        if (fromSlot.has_value()) {
            const auto it = std::find_if(
                    playerItems_.begin(), playerItems_.end(),
                    [&fromSlot](const ItemDTO& item) { return item.slot == *fromSlot; });
            if (it != playerItems_.end()) {
                const uint8_t quantity = it->count;
                emit transferRequested(chestId_, *fromSlot, static_cast<uint8_t>(chestSlot),
                                       quantity, 0);
            }
        }
    } else if (playerSlot >= 0) {
        const auto transfer = DragPayload::decodeChest(mime);
        if (transfer.has_value() && transfer->slot < DragPayload::CHEST_SLOTS) {
            emit transferRequested(chestId_, static_cast<uint8_t>(playerSlot), transfer->slot,
                                   transfer->count, 1);
        }
    }
    event->acceptProposedAction();
}

bool ChestOverlay::eventFilter(QObject* watched, QEvent* event) {
    QLabel* label = qobject_cast<QLabel*>(watched);
    const int chestSlot = labelSlot(slots_, label);
    const int playerSlot = labelSlot(playerSlots_, label);
    if (chestSlot < 0 && playerSlot < 0) {
        return false;
    }
    if (event->type() == QEvent::DragEnter) {
        dragEnterEvent(static_cast<QDragEnterEvent*>(event));
        return true;
    }
    if (event->type() == QEvent::Drop) {
        handleDrop(static_cast<QDropEvent*>(event), label);
        return true;
    }
    if (event->type() == QEvent::MouseButtonPress) {
        dragOrigin_ = static_cast<QMouseEvent*>(event)->pos();
        return true;
    }
    if (event->type() == QEvent::MouseButtonRelease) {
        dragOrigin_.reset();
        return true;
    }
    if (event->type() != QEvent::MouseMove || !dragOrigin_.has_value()) {
        return false;
    }

    auto* mouse = static_cast<QMouseEvent*>(event);
    if (!(mouse->buttons() & Qt::LeftButton) ||
        (mouse->pos() - *dragOrigin_).manhattanLength() < QApplication::startDragDistance()) {
        return true;
    }
    dragOrigin_.reset();

    const bool fromChest = chestSlot >= 0;
    const uint8_t slot = static_cast<uint8_t>(fromChest ? chestSlot : playerSlot);
    const auto& items = fromChest ? chestItems_ : playerItems_;
    const auto it = std::find_if(items.begin(), items.end(),
                                 [slot](const ItemDTO& item) { return item.slot == slot; });
    if (it == items.end()) {
        return true;
    }
    auto* drag = new QDrag(label);
    auto* mime = new QMimeData();
    if (fromChest) {
        mime->setData(DragPayload::chestSlotMime(),
                      DragPayload::encode({chestId_, slot, it->count}));
    } else {
        mime->setData(DragPayload::playerSlotMime(), QByteArray::number(slot));
    }
    drag->setMimeData(mime);
    drag->setPixmap(HotbarIcon::withCount(ItemIcon::get(it->itemId), it->count, it->quality));
    drag->exec(Qt::CopyAction);
    return true;
}

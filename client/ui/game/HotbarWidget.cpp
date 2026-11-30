#include "ui/game/HotbarWidget.h"

#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMimeData>
#include <QMouseEvent>
#include <QPixmap>

#include "client/game/ClientState.h"
#include "common/constants/model/ItemId.h"
#include "game/ItemRules.h"
#include "render/sprites/DragPayload.h"
#include "ui/widgets/UiTheme.h"

HotbarWidget::HotbarWidget(ClientState& state, QWidget* parent): WoodPanel(parent), state_(state) {
    setInnerOnly(true);
    setFixedSize(560, 84);
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(28, 18, 28, 18);
    layout->setSpacing(6);
    for (int i = 0; i < DragPayload::HOTBAR_SLOTS; ++i) {
        auto* slot = new QLabel(this);
        slot->setFixedSize(44, 44);
        UiTheme::applyHotbarSlot(slot, false);
        slot->setAlignment(Qt::AlignCenter);
        slot->setAcceptDrops(true);
        slot->setText(QString::number(i + 1));
        layout->addWidget(slot);
        slots_.push_back(slot);
        slot->installEventFilter(this);
    }
    // No va en el layout del padre: con stretch, el GameView terminaba tapándolo.
}

void HotbarWidget::render(uint8_t selectedSlot) {
    QString key = QString::number(selectedSlot);
    const PlayerDTO* player = state_.ownPlayer();
    if (player != nullptr) {
        for (const ItemDTO& item: player->inventory) {
            key += QString("|%1/%2/%3").arg(item.itemId).arg(item.count).arg(item.slot);
        }
    }
    if (key == lastKey_) {
        return;
    }
    lastKey_ = key;

    for (int i = 0; i < DragPayload::HOTBAR_SLOTS && i < slots_.size(); ++i) {
        QLabel* slot = slots_[i];
        UiTheme::applyHotbarSlot(slot, i == selectedSlot);
        const ItemDTO* item = state_.itemInSlot(static_cast<uint8_t>(i));
        if (item == nullptr) {
            slot->setPixmap(QPixmap());
            slot->setText(QString::number(i + 1));
            slot->setToolTip(QString());
        } else {
            slot->setPixmap(ItemRules::hotbarIcon(item->itemId, item->count, item->quality));
            slot->setText(QString());
            slot->setToolTip(QString("Slot %1 — x%2").arg(i + 1).arg(item->count));
        }
    }
}

void HotbarWidget::reset() { lastKey_.clear(); }

void HotbarWidget::reposition() {
    QWidget* host = parentWidget();
    if (host == nullptr) {
        return;
    }
    setGeometry((host->width() - width()) / 2, host->height() - height() - 8, width(), height());
    raise();
}

bool HotbarWidget::eventFilter(QObject* watched, QEvent* event) {
    auto* slot = qobject_cast<QLabel*>(watched);
    const int index = slot != nullptr ? slots_.indexOf(slot) : -1;
    if (index < 0) {
        return false;
    }
    if (event->type() == QEvent::DragEnter) {
        auto* dragEvent = static_cast<QDragEnterEvent*>(event);
        const QMimeData* mime = dragEvent->mimeData();
        if (mime->hasFormat(DragPayload::chestSlotMime()) ||
            mime->hasFormat(DragPayload::decorationMime())) {
            dragEvent->acceptProposedAction();
        }
        return true;
    }
    if (event->type() == QEvent::Drop) {
        auto* dropEvent = static_cast<QDropEvent*>(event);
        const auto transfer = DragPayload::decodeChest(dropEvent->mimeData());
        if (transfer.has_value()) {
            emit chestDropRequested(transfer->chestId, static_cast<uint8_t>(index), transfer->slot,
                                    transfer->count);
        }
        const auto placed = DragPayload::decodePlacedObject(dropEvent->mimeData());
        if (placed.has_value()) {
            emit objectPickupRequested(placed->id, placed->type);
        }
        dropEvent->acceptProposedAction();
        return true;
    }
    if (event->type() != QEvent::MouseButtonPress && event->type() != QEvent::MouseMove &&
        event->type() != QEvent::MouseButtonRelease) {
        return false;
    }

    auto* mouse = static_cast<QMouseEvent*>(event);
    if (event->type() == QEvent::MouseButtonPress) {
        dragOrigin_ = mouse->pos();
        if (mouse->button() == Qt::LeftButton) {
            emit slotSelected(static_cast<uint8_t>(index));
        }
        return true;
    }
    if (event->type() == QEvent::MouseButtonRelease) {
        dragOrigin_.reset();
        return true;
    }
    if (!dragOrigin_.has_value() || !(mouse->buttons() & Qt::LeftButton) ||
        (mouse->pos() - *dragOrigin_).manhattanLength() < QApplication::startDragDistance()) {
        return true;
    }
    dragOrigin_.reset();

    // Cualquier ítem no inicial puede arrastrarse: soltar sobre el mapa lo valida como
    // decoración, y soltar sobre el cofre lo deposita. Herramientas y cama quedan afuera.
    const ItemDTO* item = state_.itemInSlot(static_cast<uint8_t>(index));
    if (item == nullptr || item->itemId == static_cast<uint16_t>(ItemId::BED) ||
        ItemRules::toolForItem(item->itemId).has_value()) {
        return true;
    }
    auto* drag = new QDrag(slot);
    auto* mime = new QMimeData();
    mime->setData(DragPayload::playerSlotMime(), QByteArray::number(index));
    drag->setMimeData(mime);
    drag->setPixmap(ItemRules::hotbarIcon(item->itemId, item->count, item->quality));
    drag->exec(Qt::CopyAction);
    return true;
}

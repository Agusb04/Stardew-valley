#ifndef DRAG_PAYLOAD_H
#define DRAG_PAYLOAD_H
#pragma once

#include <QByteArray>
#include <QMimeData>
#include <QString>
#include <algorithm>
#include <cstdint>
#include <optional>

// Protocolo interno del drag&drop entre la hotbar, el mapa y los cofres.
// Los literales y el formato son los mismos de siempre: cambiarlos rompería los tres flujos
// silenciosamente, porque Qt no valida el contenido de un QMimeData.
namespace DragPayload {

inline constexpr int HOTBAR_SLOTS = 9;
inline constexpr int CHEST_SLOTS = 30;
inline constexpr int MAX_TRANSFER = 50;

inline QString playerSlotMime() { return QStringLiteral("application/x-tp-slot"); }
inline QString chestSlotMime() { return QStringLiteral("application/x-tp-chest-slot"); }
inline QString decorationMime() { return QStringLiteral("application/x-tp-decoration"); }

inline QByteArray encodeDecoration(uint16_t decorationId) {
    return QByteArray::number(decorationId);
}

inline std::optional<uint16_t> decodeDecoration(const QMimeData* mime) {
    if (mime == nullptr || !mime->hasFormat(decorationMime())) {
        return std::nullopt;
    }
    bool ok = false;
    const int id = mime->data(decorationMime()).toInt(&ok);
    if (!ok || id < 0 || id > 65535) {
        return std::nullopt;
    }
    return static_cast<uint16_t>(id);
}

struct ChestTransfer {
    uint16_t chestId{0};
    uint8_t slot{0};
    uint8_t count{0};
};

inline QByteArray encode(const ChestTransfer& transfer) {
    return QStringLiteral("%1:%2:%3")
            .arg(transfer.chestId)
            .arg(transfer.slot)
            .arg(transfer.count)
            .toUtf8();
}

inline std::optional<ChestTransfer> decodeChest(const QMimeData* mime) {
    if (mime == nullptr || !mime->hasFormat(chestSlotMime())) {
        return std::nullopt;
    }
    const auto parts = mime->data(chestSlotMime()).split(':');
    if (parts.size() != 3) {
        return std::nullopt;
    }
    bool okId = false;
    bool okSlot = false;
    bool okCount = false;
    const int chestId = parts[0].toInt(&okId);
    const int slot = parts[1].toInt(&okSlot);
    const int count = parts[2].toInt(&okCount);
    if (!okId || !okSlot || !okCount) {
        return std::nullopt;
    }
    return ChestTransfer{static_cast<uint16_t>(chestId), static_cast<uint8_t>(slot),
                         static_cast<uint8_t>(std::min(count, MAX_TRANSFER))};
}

inline std::optional<uint8_t> decodePlayerSlot(const QMimeData* mime, int slotCount) {
    if (mime == nullptr || !mime->hasFormat(playerSlotMime())) {
        return std::nullopt;
    }
    bool ok = false;
    const int slot = mime->data(playerSlotMime()).toInt(&ok);
    if (!ok || slot < 0 || slot >= slotCount) {
        return std::nullopt;
    }
    return static_cast<uint8_t>(slot);
}

}  // namespace DragPayload

#endif  // DRAG_PAYLOAD_H

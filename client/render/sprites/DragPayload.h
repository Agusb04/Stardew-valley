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

// Los ids de cofres y muebles se numeran por separado, así que el tipo viaja con el id.
struct PlacedObject {
    uint16_t id{0};
    uint8_t type{0};  // EntityDTO::entityType
};

inline QByteArray encodePlacedObject(const PlacedObject& object) {
    return QStringLiteral("%1:%2").arg(object.id).arg(object.type).toUtf8();
}

inline std::optional<PlacedObject> decodePlacedObject(const QMimeData* mime) {
    if (mime == nullptr || !mime->hasFormat(decorationMime())) {
        return std::nullopt;
    }
    const auto parts = mime->data(decorationMime()).split(':');
    if (parts.size() != 2) {
        return std::nullopt;
    }
    bool okId = false;
    bool okType = false;
    const int id = parts[0].toInt(&okId);
    const int type = parts[1].toInt(&okType);
    if (!okId || !okType || id < 0 || id > 65535 || type < 0 || type > 255) {
        return std::nullopt;
    }
    return PlacedObject{static_cast<uint16_t>(id), static_cast<uint8_t>(type)};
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

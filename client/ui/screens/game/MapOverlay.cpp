#include "MapOverlay.h"

#include <algorithm>
#include <utility>

#include "OverlayUtils.h"
#include "common/snapshots/PositionScale.h"

MapOverlay::MapOverlay(QWidget* parent): QWidget(parent) {
    OverlayUtils::makePopup(this);
    setWindowTitle("Mapa general");
    setStyleSheet("background: #101018;");
    resize(640, 520);
}

void MapOverlay::setData(std::shared_ptr<const WorldMap> world, const Snapshot& snapshot) {
    world_ = std::move(world);
    snapshot_ = snapshot;
    update();
}

void MapOverlay::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(16, 16, 24));
    if (!world_) {
        painter.drawText(rect(), Qt::AlignCenter, "Mapa no disponible");
        return;
    }

    int minX = 0, minY = 0, maxX = 1, maxY = 1;
    for (const Placement& p: world_->layout) {
        minX = std::min(minX, static_cast<int>(p.x));
        minY = std::min(minY, static_cast<int>(p.y));
        const Zone* zone = world_->findZone(p.zone, 0);
        if (zone != nullptr) {
            maxX = std::max(maxX, static_cast<int>(p.x + zone->width));
            maxY = std::max(maxY, static_cast<int>(p.y + zone->height));
        }
    }
    const float scale = std::min(static_cast<float>(width() - 40) / (maxX - minX),
                                 static_cast<float>(height() - 40) / (maxY - minY));
    const auto toX = [&](float x) { return 20 + (x - minX) * scale; };
    const auto toY = [&](float y) { return 20 + (y - minY) * scale; };

    for (const Placement& p: world_->layout) {
        const Zone* zone = world_->findZone(p.zone, 0);
        if (zone == nullptr) {
            continue;
        }
        const QRectF cell(toX(p.x), toY(p.y), zone->width * scale, zone->height * scale);
        painter.fillRect(cell, QColor(OverlayUtils::zoneColor(p.zone)));
        painter.drawRect(cell);
        painter.drawText(cell, Qt::AlignCenter, QString::fromStdString(zone->name));
    }

    painter.setBrush(Qt::white);
    for (const PlayerDTO& player: snapshot_.players) {
        const Placement* place = world_->findPlacement(static_cast<MapZone>(player.zone));
        float wx = PositionScale::toCells(player.x);
        float wy = PositionScale::toCells(player.y);
        if (place != nullptr) {
            wx += place->x;
            wy += place->y;
        }
        painter.drawEllipse(QPointF(toX(wx), toY(wy)), 4, 4);
        painter.drawText(QPointF(toX(wx) + 6, toY(wy)), QString::fromStdString(player.name));
    }
}

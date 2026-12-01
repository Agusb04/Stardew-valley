#include "MapOverlay.h"

#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPen>
#include <algorithm>
#include <utility>

#include "common/snapshots/PositionScale.h"
#include "ui/game/overlays/OverlayUtils.h"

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

namespace {

constexpr int MARGIN = 20;
constexpr int ZONE_FONT_MAX_PX = 14;
constexpr int ZONE_FONT_MIN_PX = 8;
constexpr int PLAYER_FONT_PX = 10;
constexpr int PLAYER_LABEL_MAX_PX = 90;

// Texto claro sobre fondos oscuros y oscuro sobre fondos claros.
QColor contrastFor(const QColor& background) {
    return background.lightness() > 140 ? QColor(32, 24, 16) : QColor(255, 248, 231);
}

// Achica la letra hasta que el nombre entre en el ancho; si ni así entra, lo recorta con "…".
QString fitText(QPainter& painter, const QString& text, int maxWidth) {
    QFont font = painter.font();
    for (int px = ZONE_FONT_MAX_PX; px >= ZONE_FONT_MIN_PX; --px) {
        font.setPixelSize(px);
        painter.setFont(font);
        if (painter.fontMetrics().horizontalAdvance(text) <= maxWidth) {
            return text;
        }
    }
    return painter.fontMetrics().elidedText(text, Qt::ElideRight, maxWidth);
}

void drawZone(QPainter& painter, const QRectF& cell, const QString& name, const QColor& color) {
    painter.setPen(QPen(color.darker(160), 2));
    painter.setBrush(color);
    painter.drawRoundedRect(cell, 6, 6);

    painter.setPen(contrastFor(color));
    const int maxWidth = std::max(0, static_cast<int>(cell.width()) - 10);
    const QString text = fitText(painter, name, maxWidth);
    painter.drawText(cell.adjusted(4, 0, -4, 0), Qt::AlignCenter | Qt::TextSingleLine, text);
}

// El nombre va en una etiqueta oscura que nunca se sale de la ventana.
void drawPlayer(QPainter& painter, const QPointF& point, const QString& name,
                const QRectF& bounds) {
    painter.setPen(QPen(Qt::white, 2));
    painter.setBrush(QColor(214, 90, 60));
    painter.drawEllipse(point, 5, 5);

    QFont font = painter.font();
    font.setPixelSize(PLAYER_FONT_PX);
    font.setBold(true);
    painter.setFont(font);
    const QFontMetrics metrics(font);
    const QString text = metrics.elidedText(name, Qt::ElideRight, PLAYER_LABEL_MAX_PX);
    const QSizeF size(metrics.horizontalAdvance(text) + 8, metrics.height() + 2);

    qreal x = point.x() + 8;
    if (x + size.width() > bounds.right()) {
        x = point.x() - 8 - size.width();
    }
    qreal y = point.y() - size.height() / 2;
    x = std::clamp(x, bounds.left(), std::max(bounds.left(), bounds.right() - size.width()));
    y = std::clamp(y, bounds.top(), std::max(bounds.top(), bounds.bottom() - size.height()));
    const QRectF label(QPointF(x, y), size);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(16, 16, 24, 210));
    painter.drawRoundedRect(label, 4, 4);
    painter.setPen(QColor(255, 248, 231));
    painter.drawText(label, Qt::AlignCenter | Qt::TextSingleLine, text);
}

}  // namespace

void MapOverlay::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.fillRect(rect(), QColor(16, 16, 24));
    if (!world_) {
        painter.setPen(QColor(255, 248, 231));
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
    const float scale = std::min(static_cast<float>(width() - 2 * MARGIN) / (maxX - minX),
                                 static_cast<float>(height() - 2 * MARGIN) / (maxY - minY));
    const auto toX = [&](float x) { return MARGIN + (x - minX) * scale; };
    const auto toY = [&](float y) { return MARGIN + (y - minY) * scale; };

    QFont font = painter.font();
    font.setBold(true);
    painter.setFont(font);
    for (const Placement& p: world_->layout) {
        const Zone* zone = world_->findZone(p.zone, 0);
        if (zone == nullptr) {
            continue;
        }
        const QRectF cell(toX(p.x), toY(p.y), zone->width * scale, zone->height * scale);
        drawZone(painter, cell.adjusted(1, 1, -1, -1), QString::fromStdString(zone->name),
                 QColor(OverlayUtils::zoneColor(p.zone)));
    }

    const QRectF bounds = QRectF(rect()).adjusted(4, 4, -4, -4);
    for (const PlayerDTO& player: snapshot_.players) {
        const Placement* place = world_->findPlacement(static_cast<MapZone>(player.zone));
        float wx = PositionScale::toCells(player.x);
        float wy = PositionScale::toCells(player.y);
        if (place != nullptr) {
            wx += place->x;
            wy += place->y;
        }
        drawPlayer(painter, QPointF(toX(wx), toY(wy)), QString::fromStdString(player.name), bounds);
    }
}

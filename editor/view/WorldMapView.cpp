#include "editor/view/WorldMapView.h"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QMouseEvent>
#include <QPen>
#include <QString>
#include <algorithm>
#include <cmath>

#include "common/map/WorldLayout.h"
#include "common/map/ZoneCatalog.h"

namespace {

// Cuántos píxeles mide una celda del mapa mundi en pantalla.
constexpr int CELL_PIXELS = 5;

// Cada dibujo de zona guarda en su "data" 0 cuál zona es (el valor numérico de MapZone).
constexpr int ZONE_DATA_KEY = 0;

constexpr qreal Z_ZONE = 0;
constexpr qreal Z_SEAM = 1;
constexpr qreal Z_LABEL = 2;

// Un color distinto para cada zona exterior, sacado de su posición en el catálogo.
QColor zoneColor(MapZone zone) {
    int index = 0;
    for (const ZoneInfo& info: zoneCatalog()) {
        if (info.type == zone) {
            break;
        }
        ++index;
    }
    return QColor::fromHsv((index * 47) % 360, 70, 235);
}

QColor seamColor(const Seam& seam) {
    if (seam.mismatches > 0) {
        return QColor(210, 40, 40);  // los bordes no coinciden
    }
    if (seam.openings > 0) {
        return QColor(30, 160, 60);  // se puede pasar caminando
    }
    return QColor(140, 140, 140);  // se tocan pero no hay ninguna abertura
}

}  // namespace

WorldMapView::WorldMapView(QWidget* parent):
        QGraphicsView(parent), world(new QGraphicsScene(this)) {
    setScene(world);
    setBackgroundBrush(QColor(245, 245, 245));
}

void WorldMapView::showWorld(const WorldMap& map) {
    world->clear();

    qreal right = 0;
    qreal bottom = 0;
    for (const ZoneInfo& info: zoneCatalog()) {
        const std::optional<WorldRect> rect = placedRect(map, info.type);
        if (info.kind != ZoneKind::OUTDOOR || !rect.has_value()) {
            continue;
        }
        const QRectF area(0, 0, rect->width * CELL_PIXELS, rect->height * CELL_PIXELS);
        auto* box = world->addRect(area, QPen(QColor(60, 60, 60), 1), QBrush(zoneColor(info.type)));
        box->setPos(rect->x * CELL_PIXELS, rect->y * CELL_PIXELS);
        box->setZValue(Z_ZONE);
        box->setData(ZONE_DATA_KEY, static_cast<int>(info.type));
        box->setToolTip(QString::fromStdString(info.label) +
                        QStringLiteral(" (%1 x %2 celdas)").arg(rect->width).arg(rect->height));

        // El nombre va como hijo del rectángulo: se mueve con él al arrastrarlo.
        auto* label = new QGraphicsSimpleTextItem(QString::fromStdString(info.label), box);
        label->setPos(4, 4);
        label->setZValue(Z_LABEL);

        right = std::max(right, (rect->x + rect->width) * static_cast<qreal>(CELL_PIXELS));
        bottom = std::max(bottom, (rect->y + rect->height) * static_cast<qreal>(CELL_PIXELS));
    }

    for (const Seam& seam: findSeams(map)) {
        auto* line = world->addLine(seam.fromX * CELL_PIXELS, seam.fromY * CELL_PIXELS,
                                    seam.toX * CELL_PIXELS, seam.toY * CELL_PIXELS,
                                    QPen(seamColor(seam), 4));
        line->setZValue(Z_SEAM);
        line->setToolTip(QStringLiteral("%1 y %2: %3 pasos, %4 celdas que no coinciden")
                                 .arg(QString::fromStdString(zoneLabel(seam.first, 0)),
                                      QString::fromStdString(zoneLabel(seam.second, 0)))
                                 .arg(seam.openings)
                                 .arg(seam.mismatches));
    }

    world->setSceneRect(0, 0, right, bottom);
}

QGraphicsItem* WorldMapView::zoneItemAt(const QPoint& windowPosition) const {
    const QList<QGraphicsItem*> hits = items(windowPosition);
    for (QGraphicsItem* item: hits) {
        // El nombre es hijo del rectángulo: se sube hasta el dibujo que tiene la zona.
        for (QGraphicsItem* candidate = item; candidate != nullptr;
             candidate = candidate->parentItem()) {
            if (candidate->data(ZONE_DATA_KEY).isValid()) {
                return candidate;
            }
        }
    }
    return nullptr;
}

void WorldMapView::mouseDoubleClickEvent(QMouseEvent* event) {
    QGraphicsItem* item = zoneItemAt(event->pos());
    if (event->button() == Qt::LeftButton && item != nullptr) {
        emit zoneActivated(static_cast<MapZone>(item->data(ZONE_DATA_KEY).toInt()));
        return;
    }
    QGraphicsView::mouseDoubleClickEvent(event);
}

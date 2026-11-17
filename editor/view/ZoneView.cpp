#include "editor/view/ZoneView.h"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QGraphicsEllipseItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QMouseEvent>
#include <QPen>
#include <QPoint>
#include <QScrollBar>
#include <QString>
#include <QWheelEvent>
#include <cmath>

#include "editor/view/Tileset.h"

namespace {

// Lado de cada celda dibujada, en píxeles.
constexpr int CELL_SIZE = 24;

// Color del suelo según el número de tile. El 0 significa "vacío". Los números 1 a 3 son los que
// usa el mapa de ejemplo; cualquier otro número recibe un color distinto calculado a partir de él.
QColor groundColor(uint16_t tile) {
    switch (tile) {
        case 0:
            return QColor(40, 40, 40);  // vacío
        case 1:
            return QColor(96, 160, 72);  // pasto
        case 2:
            return QColor(176, 128, 80);  // madera
        case 3:
            return QColor(130, 130, 140);  // piedra
        default:
            return QColor::fromHsv((tile * 47) % 360, 120, 200);
    }
}

// Nombre de una zona para mostrar en los textos (por ejemplo "Mazmorra, nivel 3").
QString zoneName(MapZone zone, uint8_t level) {
    switch (zone) {
        case MapZone::FARM:
            return QStringLiteral("la granja");
        case MapZone::CABIN:
            return QStringLiteral("la cabaña");
        case MapZone::TOWN_MARKET:
            return QStringLiteral("el mercado");
        case MapZone::COMMUNITY_CENTER:
            return QStringLiteral("el centro comunitario");
        case MapZone::DUNGEON:
            return QStringLiteral("la mazmorra (nivel %1)").arg(level);
    }
    return QStringLiteral("?");
}

QString npcName(NpcType npc) {
    switch (npc) {
        case NpcType::MARNIE:
            return QStringLiteral("Marnie");
        case NpcType::CLINT:
            return QStringLiteral("Clint");
        case NpcType::PIERRE:
            return QStringLiteral("Pierre");
        case NpcType::ROBIN:
            return QStringLiteral("Robin");
    }
    return QStringLiteral("?");
}

// Cómo se dibuja un marcador: la letra que lleva y su color de fondo.
struct MarkerLook {
    QString letter;
    QColor color;
};

MarkerLook markerLook(MarkerType type) {
    switch (type) {
        case MarkerType::CABIN:
            return {QStringLiteral("H"), QColor(200, 90, 60)};
        case MarkerType::BED:
            return {QStringLiteral("C"), QColor(90, 120, 220)};
        case MarkerType::NPC:
            return {QStringLiteral("N"), QColor(230, 190, 40)};
        case MarkerType::DOOR:
            return {QStringLiteral("P"), QColor(150, 80, 200)};
        case MarkerType::STAIRS:
            return {QStringLiteral("E"), QColor(40, 170, 170)};
    }
    return {QStringLiteral("?"), Qt::white};
}

// El texto que aparece al dejar el mouse sobre un marcador.
QString markerDescription(const Marker& marker) {
    QString text;
    switch (marker.type) {
        case MarkerType::CABIN:
            text = QStringLiteral("Cabaña");
            break;
        case MarkerType::BED:
            text = QStringLiteral("Cama");
            break;
        case MarkerType::NPC:
            text = marker.npc.has_value() ? QStringLiteral("Comerciante: ") + npcName(*marker.npc) :
                                            QStringLiteral("Comerciante (sin nombre)");
            break;
        case MarkerType::DOOR:
            text = QStringLiteral("Puerta");
            break;
        case MarkerType::STAIRS:
            text = QStringLiteral("Escalera");
            break;
    }
    if (marker.destination.has_value()) {
        text += QStringLiteral(" hacia ") +
                zoneName(marker.destination->zone, marker.destination->level);
    }
    return text + QStringLiteral(" (celda %1, %2)").arg(marker.x).arg(marker.y);
}

}  // namespace

ZoneView::ZoneView(QWidget* parent): QGraphicsView(parent), scene(new QGraphicsScene(this)) {
    setScene(scene);
    setBackgroundBrush(QColor(25, 25, 25));
    // El arrastre de la vista lo hacemos nosotros con el botón del medio (ver mousePressEvent).
    setDragMode(QGraphicsView::NoDrag);
    // Sin esto, Qt solo avisa del movimiento del mouse mientras hay un botón apretado.
    setMouseTracking(true);
    viewport()->setMouseTracking(true);
}

void ZoneView::showZone(const Zone& zone, const Tileset* groundTiles, const Tileset* objectTiles) {
    scene->clear();
    collisionItems.clear();  // scene->clear() ya borró esos dibujos
    zoneWidth = zone.width;
    zoneHeight = zone.height;

    for (int32_t y = 0; y < zone.height; ++y) {
        for (int32_t x = 0; x < zone.width; ++x) {
            const size_t index = zone.index(x, y);
            const qreal left = static_cast<qreal>(x) * CELL_SIZE;
            const qreal top = static_cast<qreal>(y) * CELL_SIZE;

            // 1. El suelo, con un borde finito para que se vea la grilla. Si hay imagen del tile,
            //    se dibuja encima de un fondo oscuro; si no, se usa un color de reemplazo.
            const uint16_t groundTile = zone.ground.cells[index];
            const bool hasGroundImage = groundTiles != nullptr && groundTiles->isLoaded();
            scene->addRect(left, top, CELL_SIZE, CELL_SIZE, QPen(QColor(0, 0, 0, 60)),
                           QBrush(hasGroundImage ? QColor(40, 40, 40) : groundColor(groundTile)));
            if (hasGroundImage && groundTile != 0) {
                addTileImage(groundTiles->tile(groundTile), left, top);
            }

            // 2. El objeto de encima, si hay uno.
            const uint16_t objectTile = zone.objects.cells[index];
            if (objectTile != 0) {
                if (objectTiles != nullptr && objectTiles->isLoaded()) {
                    addTileImage(objectTiles->tile(objectTile), left, top);
                } else {
                    const int margin = CELL_SIZE / 4;
                    scene->addEllipse(left + margin, top + margin, CELL_SIZE - 2 * margin,
                                      CELL_SIZE - 2 * margin, QPen(Qt::NoPen),
                                      QBrush(QColor(60, 40, 20)));
                }
            }

            // 3. El velo rojo si la celda está bloqueada.
            if (zone.collision.cells[index] != 0) {
                QGraphicsRectItem* veil =
                        scene->addRect(left, top, CELL_SIZE, CELL_SIZE, QPen(Qt::NoPen),
                                       QBrush(QColor(220, 30, 30, 110)));
                veil->setVisible(collisionVisible);
                collisionItems.push_back(veil);
            }
        }
    }

    // 4. Los marcadores van arriba de todo.
    for (const Marker& marker: zone.markers) {
        const MarkerLook look = markerLook(marker.type);
        const qreal left = static_cast<qreal>(marker.x) * CELL_SIZE;
        const qreal top = static_cast<qreal>(marker.y) * CELL_SIZE;

        QGraphicsRectItem* box = scene->addRect(left + 2, top + 2, CELL_SIZE - 4, CELL_SIZE - 4,
                                                QPen(Qt::black), QBrush(look.color));
        box->setToolTip(markerDescription(marker));

        QGraphicsSimpleTextItem* letter = scene->addSimpleText(look.letter);
        QFont font = letter->font();
        font.setBold(true);
        letter->setFont(font);
        letter->setBrush(QBrush(Qt::white));
        letter->setPos(left + (CELL_SIZE - letter->boundingRect().width()) / 2,
                       top + (CELL_SIZE - letter->boundingRect().height()) / 2);
        letter->setToolTip(markerDescription(marker));
    }

    setSceneRect(scene->itemsBoundingRect());
}

void ZoneView::setCollisionVisible(bool visible) {
    collisionVisible = visible;
    for (QGraphicsItem* item: collisionItems) {
        item->setVisible(visible);
    }
}

void ZoneView::addTileImage(const QPixmap& image, qreal left, qreal top) {
    QGraphicsPixmapItem* item = scene->addPixmap(image);
    item->setPos(left, top);
    // El tile mide 16 píxeles y la celda se dibuja más grande: se agranda para que encaje.
    item->setScale(static_cast<qreal>(CELL_SIZE) / Tileset::TILE_SIZE);
}

bool ZoneView::cellAt(const QPoint& windowPosition, int& x, int& y) const {
    // 1. De posición en la ventana a posición en el lienzo (esto tiene en cuenta el zoom y el
    //    scroll). 2. De posición en el lienzo a número de celda: se divide por el lado de la celda.
    const QPointF scenePosition = mapToScene(windowPosition);
    x = static_cast<int>(std::floor(scenePosition.x() / CELL_SIZE));
    y = static_cast<int>(std::floor(scenePosition.y() / CELL_SIZE));
    return x >= 0 && y >= 0 && x < zoneWidth && y < zoneHeight;
}

void ZoneView::mouseMoveEvent(QMouseEvent* event) {
    QGraphicsView::mouseMoveEvent(event);

    // Mientras se arrastra con el botón del medio, se mueven las barras de scroll lo mismo que
    // se movió el mouse.
    if (isPanning) {
        const QPoint moved = event->pos() - lastPanPosition;
        lastPanPosition = event->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - moved.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - moved.y());
    }

    int x = -1;
    int y = -1;
    if (!cellAt(event->pos(), x, y)) {
        x = -1;
        y = -1;
    }
    if (x != hoveredX || y != hoveredY) {  // solo se avisa cuando cambia de celda
        hoveredX = x;
        hoveredY = y;
        emit cellHovered(x, y);

        // Si hay una pasada en curso, la celda nueva también es parte de ella.
        if (isDrawing && x >= 0 && (event->buttons() & Qt::LeftButton)) {
            lastDrawnX = x;
            lastDrawnY = y;
            emit cellDragged(x, y);
        }
    }
}

void ZoneView::mousePressEvent(QMouseEvent* event) {
    QGraphicsView::mousePressEvent(event);

    if (event->button() == Qt::MiddleButton) {  // empieza a mover la vista
        isPanning = true;
        lastPanPosition = event->pos();
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    int x = 0;
    int y = 0;
    if (event->button() == Qt::LeftButton && cellAt(event->pos(), x, y)) {
        isDrawing = true;  // empieza una pasada
        lastDrawnX = x;
        lastDrawnY = y;
        emit cellClicked(x, y);
    }
}

void ZoneView::mouseReleaseEvent(QMouseEvent* event) {
    QGraphicsView::mouseReleaseEvent(event);
    if (event->button() == Qt::MiddleButton) {  // termina de mover la vista
        isPanning = false;
        unsetCursor();
    }
    if (event->button() == Qt::LeftButton && isDrawing) {  // termina la pasada
        isDrawing = false;
        emit strokeFinished();
    }
}

void ZoneView::leaveEvent(QEvent* event) {
    QGraphicsView::leaveEvent(event);
    if (hoveredX != -1 || hoveredY != -1) {  // el mouse salió de la vista
        hoveredX = -1;
        hoveredY = -1;
        emit cellHovered(-1, -1);
    }
}

void ZoneView::wheelEvent(QWheelEvent* event) {
    if ((event->modifiers() & Qt::ControlModifier) == 0) {
        QGraphicsView::wheelEvent(event);  // sin Ctrl: scroll normal
        return;
    }
    const qreal factor = event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
    scale(factor, factor);
}

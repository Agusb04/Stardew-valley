#include "editor/view/ZoneView.h"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QGraphicsColorizeEffect>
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
#include <memory>

#include "common/map/SpritePlacement.h"
#include "common/map/ZoneCatalog.h"
#include "editor/view/SpriteImages.h"
#include "editor/view/TileAtlas.h"
#include "editor/view/Tileset.h"

QString zoneTabTitle(const ZoneInfo& info) {
    QString title = QString::fromStdString(info.label);
    title[0] = title[0].toUpper();
    return title + (info.kind == ZoneKind::OUTDOOR ? QStringLiteral(" (exterior)") :
                                                     QStringLiteral(" (interior)"));
}

namespace {
constexpr qreal Z_COLLISION = 1;
constexpr qreal Z_SPRITE = 2;
constexpr qreal Z_MARKER = 4;
constexpr qreal Z_GHOST = 10;

constexpr int CELL_SIZE = 24;

QColor groundColor(uint16_t tile) {
    switch (tile) {
        case 0:
            return QColor(40, 40, 40);
        case 1:
            return QColor(96, 160, 72);
        case 2:
            return QColor(176, 128, 80);
        case 3:
            return QColor(130, 130, 140);
        default:
            return QColor::fromHsv((tile * 47) % 360, 120, 200);
    }
}

QString zoneName(MapZone zone, uint8_t level) {
    return QString::fromStdString(zoneLabel(zone, level));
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

    setDragMode(QGraphicsView::NoDrag);

    setMouseTracking(true);
    viewport()->setMouseTracking(true);
}

ZoneView::~ZoneView() = default;

void ZoneView::showZone(const Zone& zone, const TileAtlas* groundTiles, const Tileset* objectTiles,
                        const SpriteImages* spriteImages) {
    hideGhost();
    scene->clear();
    collisionItems.clear();
    zoneWidth = zone.width;
    zoneHeight = zone.height;

    for (int32_t y = 0; y < zone.height; ++y) {
        for (int32_t x = 0; x < zone.width; ++x) {
            const size_t index = zone.index(x, y);
            const qreal left = static_cast<qreal>(x) * CELL_SIZE;
            const qreal top = static_cast<qreal>(y) * CELL_SIZE;

            const uint16_t groundTile = zone.ground.cells[index];
            const bool hasGroundImage = groundTiles != nullptr && groundTiles->isLoaded();
            scene->addRect(left, top, CELL_SIZE, CELL_SIZE, QPen(QColor(0, 0, 0, 60)),
                           QBrush(hasGroundImage ? QColor(40, 40, 40) : groundColor(groundTile)));
            if (hasGroundImage && groundTile != 0) {
                addTileImage(groundTiles->tile(groundTile), left, top);
            }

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

            if (zone.collision.cells[index] != 0) {
                QGraphicsRectItem* veil =
                        scene->addRect(left, top, CELL_SIZE, CELL_SIZE, QPen(Qt::NoPen),
                                       QBrush(QColor(220, 30, 30, 110)));
                veil->setZValue(Z_COLLISION);
                veil->setVisible(collisionVisible);
                collisionItems.push_back(veil);
            }
        }
    }

    for (const PlacedSprite& sprite: zone.sprites) {
        addSprite(sprite, spriteImages);
    }

    for (const Marker& marker: zone.markers) {
        if (markerHasSprite(zone, marker)) {
            continue;
        }
        if (marker.type == MarkerType::NPC && addNpcSprite(marker, spriteImages)) {
            continue;
        }
        const MarkerLook look = markerLook(marker.type);
        const qreal left = static_cast<qreal>(marker.x) * CELL_SIZE;
        const qreal top = static_cast<qreal>(marker.y) * CELL_SIZE;

        QGraphicsRectItem* box = scene->addRect(left + 2, top + 2, CELL_SIZE - 4, CELL_SIZE - 4,
                                                QPen(Qt::black), QBrush(look.color));
        box->setToolTip(markerDescription(marker));
        box->setZValue(Z_MARKER);

        QGraphicsSimpleTextItem* letter = scene->addSimpleText(look.letter);
        QFont font = letter->font();
        font.setBold(true);
        letter->setFont(font);
        letter->setBrush(QBrush(Qt::white));
        letter->setPos(left + (CELL_SIZE - letter->boundingRect().width()) / 2,
                       top + (CELL_SIZE - letter->boundingRect().height()) / 2);
        letter->setToolTip(markerDescription(marker));
        letter->setZValue(Z_MARKER);
    }

    setSceneRect(scene->itemsBoundingRect());
}

void ZoneView::setCollisionVisible(bool visible) {
    collisionVisible = visible;
    for (QGraphicsItem* item: collisionItems) {
        item->setVisible(visible);
    }
}

void ZoneView::addSprite(const PlacedSprite& sprite, const SpriteImages* images) {
    const qreal left = static_cast<qreal>(sprite.x) * CELL_SIZE;
    const qreal bottom = static_cast<qreal>(sprite.y + sprite.height) * CELL_SIZE;
    const qreal scale = static_cast<qreal>(CELL_SIZE) / SPRITE_CELL_PIXELS;

    const SpriteDefinition* definition = findSprite(sprite.sprite);
    QPixmap image;
    if (definition != nullptr && images != nullptr) {
        image = images->pixmap(*definition);
    }

    if (image.isNull()) {
        const qreal width = static_cast<qreal>(sprite.width) * CELL_SIZE;
        const qreal height = static_cast<qreal>(sprite.height) * CELL_SIZE;
        QGraphicsRectItem* box =
                scene->addRect(left, bottom - height, width, height, QPen(QColor(255, 80, 200), 2),
                               QBrush(QColor(255, 80, 200, 70)));
        box->setZValue(Z_SPRITE);
        box->setToolTip(QStringLiteral("Sprite desconocido o sin imagen: %1")
                                .arg(QString::fromStdString(sprite.sprite)));
        return;
    }

    QGraphicsPixmapItem* item = scene->addPixmap(image);
    item->setScale(scale);
    item->setPos(left, bottom - static_cast<qreal>(image.height()) * scale);
    item->setZValue(Z_SPRITE);
    item->setToolTip(QStringLiteral("%1 (celda %2, %3)")
                             .arg(QString::fromStdString(definition->name))
                             .arg(sprite.x)
                             .arg(sprite.y));
}

bool ZoneView::addNpcSprite(const Marker& marker, const SpriteImages* images) {
    if (!marker.npc.has_value() || images == nullptr) {
        return false;
    }

    const SpriteDefinition* definition =
            findSprite("npc_" + npcName(*marker.npc).toLower().toStdString());
    if (definition == nullptr) {
        return false;
    }
    const QPixmap image = images->pixmap(*definition);
    if (image.isNull()) {
        return false;
    }

    const qreal scale = static_cast<qreal>(CELL_SIZE) / SPRITE_CELL_PIXELS;
    QGraphicsPixmapItem* item = scene->addPixmap(image);
    item->setScale(scale);
    item->setPos(static_cast<qreal>(marker.x) * CELL_SIZE,
                 static_cast<qreal>(marker.y + 1) * CELL_SIZE -
                         static_cast<qreal>(image.height()) * scale);
    item->setZValue(Z_MARKER);
    item->setToolTip(markerDescription(marker));
    return true;
}

void ZoneView::showGhost(const QPixmap& image, int widthCells, int heightCells, int cellX,
                         int cellY, bool valid) {
    const qreal scale = static_cast<qreal>(CELL_SIZE) / SPRITE_CELL_PIXELS;
    const qreal left = static_cast<qreal>(cellX) * CELL_SIZE;
    const qreal bottom = static_cast<qreal>(cellY + 1) * CELL_SIZE;

    if (ghostImage == nullptr) {
        ghostImage = std::make_unique<QGraphicsPixmapItem>(image);
        ghostImage->setZValue(Z_GHOST);
        ghostImage->setOpacity(0.65);
        scene->addItem(ghostImage.get());
        ghostFootprint = std::make_unique<QGraphicsRectItem>(0, 0, 1, 1);
        ghostFootprint->setZValue(Z_GHOST);
        scene->addItem(ghostFootprint.get());
        ghostWasValid = !valid;
    }
    ghostImage->setPixmap(image);
    ghostImage->setScale(scale);
    ghostImage->setPos(left, bottom - static_cast<qreal>(image.height()) * scale);

    const qreal width = static_cast<qreal>(widthCells) * CELL_SIZE;
    const qreal height = static_cast<qreal>(heightCells) * CELL_SIZE;
    ghostFootprint->setRect(left, bottom - height, width, height);

    if (valid != ghostWasValid) {
        ghostWasValid = valid;
        if (valid) {
            ghostImage->setGraphicsEffect(nullptr);
            ghostFootprint->setPen(QPen(QColor(80, 220, 100), 2));
            ghostFootprint->setBrush(QBrush(QColor(80, 220, 100, 35)));
        } else {
            QGraphicsColorizeEffect* tint = new QGraphicsColorizeEffect();
            tint->setColor(QColor(255, 30, 30));
            tint->setStrength(0.85);
            ghostImage->setGraphicsEffect(tint);
            ghostFootprint->setPen(QPen(QColor(255, 40, 40), 2));
            ghostFootprint->setBrush(QBrush(QColor(255, 40, 40, 90)));
        }
    }
}

void ZoneView::hideGhost() {
    // Al destruirse, un item se saca solo de la escena.
    ghostImage.reset();
    ghostFootprint.reset();
}

void ZoneView::addTileImage(const QPixmap& image, qreal left, qreal top) {
    QGraphicsPixmapItem* item = scene->addPixmap(image);
    item->setPos(left, top);

    item->setScale(static_cast<qreal>(CELL_SIZE) / Tileset::TILE_SIZE);
}

bool ZoneView::cellAt(const QPoint& windowPosition, int& x, int& y) const {
    const QPointF scenePosition = mapToScene(windowPosition);
    x = static_cast<int>(std::floor(scenePosition.x() / CELL_SIZE));
    y = static_cast<int>(std::floor(scenePosition.y() / CELL_SIZE));
    return x >= 0 && y >= 0 && x < zoneWidth && y < zoneHeight;
}

void ZoneView::mouseMoveEvent(QMouseEvent* event) {
    QGraphicsView::mouseMoveEvent(event);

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
    if (x != hoveredX || y != hoveredY) {
        hoveredX = x;
        hoveredY = y;
        emit cellHovered(x, y);

        if (isDrawing && x >= 0 && (event->buttons() & Qt::LeftButton)) {
            lastDrawnX = x;
            lastDrawnY = y;
            emit cellDragged(x, y);
        }
    }
}

void ZoneView::mousePressEvent(QMouseEvent* event) {
    QGraphicsView::mousePressEvent(event);

    if (event->button() == Qt::MiddleButton) {
        isPanning = true;
        lastPanPosition = event->pos();
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    int x = 0;
    int y = 0;
    if (event->button() == Qt::LeftButton && cellAt(event->pos(), x, y)) {
        isDrawing = true;
        lastDrawnX = x;
        lastDrawnY = y;
        emit cellClicked(x, y);
    }
}

void ZoneView::mouseReleaseEvent(QMouseEvent* event) {
    QGraphicsView::mouseReleaseEvent(event);
    if (event->button() == Qt::MiddleButton) {
        isPanning = false;
        unsetCursor();
    }
    if (event->button() == Qt::LeftButton && isDrawing) {
        isDrawing = false;
        emit strokeFinished();
    }
}

void ZoneView::leaveEvent(QEvent* event) {
    QGraphicsView::leaveEvent(event);
    if (hoveredX != -1 || hoveredY != -1) {
        hoveredX = -1;
        hoveredY = -1;
        emit cellHovered(-1, -1);
    }
}

void ZoneView::wheelEvent(QWheelEvent* event) {
    if ((event->modifiers() & Qt::ControlModifier) == 0) {
        QGraphicsView::wheelEvent(event);
        return;
    }
    const qreal factor = event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
    scale(factor, factor);
}

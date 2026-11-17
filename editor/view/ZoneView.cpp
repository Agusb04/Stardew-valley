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

#include "common/map/SpritePlacement.h"
#include "editor/view/SpriteImages.h"
#include "editor/view/TileAtlas.h"
#include "editor/view/Tileset.h"

namespace {

// Orden de dibujo, de abajo hacia arriba: el suelo y los objetos de tiles (0), el velo rojo de
// colisión, los sprites y los marcadores. El velo va DEBAJO de los sprites: como todo objeto
// bloquea el paso, si fuera encima los teñiría de rojo y no se verían bien.
constexpr qreal Z_COLLISION = 1;
constexpr qreal Z_SPRITE = 2;
constexpr qreal Z_MARKER = 4;
constexpr qreal Z_GHOST = 10;  // el fantasma va por encima de todo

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

void ZoneView::showZone(const Zone& zone, const TileAtlas* groundTiles, const Tileset* objectTiles,
                        const SpriteImages* spriteImages) {
    scene->clear();
    collisionItems.clear();  // scene->clear() ya borró esos dibujos
    ghostImage = nullptr;    // ... y el fantasma también
    ghostFootprint = nullptr;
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
                veil->setZValue(Z_COLLISION);
                veil->setVisible(collisionVisible);
                collisionItems.push_back(veil);
            }
        }
    }

    // 4. Los objetos grandes (sprites), encima del suelo.
    for (const PlacedSprite& sprite: zone.sprites) {
        addSprite(sprite, spriteImages);
    }

    // 5. Los marcadores van arriba de todo. Los comerciantes se dibujan con su sprite.
    for (const Marker& marker: zone.markers) {
        // Un marcador que creó un sprite (una puerta, una cama, un comerciante...) ya se ve con ese
        // sprite: no se dibuja la cajita aparte. Solo los marcadores sueltos (como los de mapas
        // guardados antes) se dibujan: los comerciantes con su personaje y los demás con una letra.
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
        // No se puede dibujar: se marca el lugar que ocuparía para que se note el problema.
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

    // El sprite se dibuja a su tamaño real (los píxeles de la imagen, agrandados igual que los
    // tiles), con su borde de abajo apoyado en el borde de abajo de su huella.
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
    // Los sprites de los comerciantes se llaman npc_marnie, npc_clint, npc_pierre y npc_robin.
    const SpriteDefinition* definition =
            findSprite("npc_" + npcName(*marker.npc).toLower().toStdString());
    if (definition == nullptr) {
        return false;
    }
    const QPixmap image = images->pixmap(*definition);
    if (image.isNull()) {
        return false;
    }

    // El comerciante "está parado" en la celda del marcador: su sprite se apoya en el borde de
    // abajo de esa celda y sobresale hacia arriba.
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
        ghostImage = scene->addPixmap(image);
        ghostImage->setZValue(Z_GHOST);
        ghostImage->setOpacity(0.65);
        ghostFootprint = scene->addRect(0, 0, 1, 1);
        ghostFootprint->setZValue(Z_GHOST);
        ghostWasValid = !valid;  // fuerza a pintar el estado la primera vez
    }
    ghostImage->setPixmap(image);
    ghostImage->setScale(scale);
    ghostImage->setPos(left, bottom - static_cast<qreal>(image.height()) * scale);

    // El recuadro de las celdas que ocuparía el objeto.
    const qreal width = static_cast<qreal>(widthCells) * CELL_SIZE;
    const qreal height = static_cast<qreal>(heightCells) * CELL_SIZE;
    ghostFootprint->setRect(left, bottom - height, width, height);

    if (valid != ghostWasValid) {
        ghostWasValid = valid;
        if (valid) {
            ghostImage->setGraphicsEffect(nullptr);  // el efecto anterior se borra solo
            ghostFootprint->setPen(QPen(QColor(80, 220, 100), 2));
            ghostFootprint->setBrush(QBrush(QColor(80, 220, 100, 35)));
        } else {
            // Se tiñe de rojo toda la imagen.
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
    if (ghostImage != nullptr) {
        scene->removeItem(ghostImage);
        scene->removeItem(ghostFootprint);
        delete ghostImage;
        delete ghostFootprint;
        ghostImage = nullptr;
        ghostFootprint = nullptr;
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

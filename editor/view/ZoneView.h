#pragma once

#include <QGraphicsView>
#include <QPixmap>
#include <QString>
#include <memory>
#include <vector>

#include "common/map/MapData.h"

class QGraphicsScene;
class QEvent;
class QGraphicsItem;
class QGraphicsPixmapItem;
class QGraphicsRectItem;
class SpriteImages;
struct ZoneInfo;
class TileAtlas;
class Tileset;
class QMouseEvent;
class QPoint;
class QWheelEvent;

QString zoneTabTitle(const ZoneInfo& info);

class ZoneView: public QGraphicsView {
    Q_OBJECT

public:
    explicit ZoneView(QWidget* parent = nullptr);
    ~ZoneView() override;

    void showGhost(const QPixmap& image, int widthCells, int heightCells, int cellX, int cellY,
                   bool valid);

    void hideGhost();

    void setCollisionVisible(bool visible);

    void showZone(const Zone& zone, const TileAtlas* groundTiles, const Tileset* objectTiles,
                  const SpriteImages* spriteImages);

signals:

    void cellHovered(int x, int y);

    void cellClicked(int x, int y);

    void cellDragged(int x, int y);

    void strokeFinished();

protected:
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

    void wheelEvent(QWheelEvent* event) override;

private:
    void addSprite(const PlacedSprite& sprite, const SpriteImages* images);

    void addTileImage(const QPixmap& image, qreal left, qreal top);

    bool cellAt(const QPoint& windowPosition, int& x, int& y) const;

    bool addNpcSprite(const Marker& marker, const SpriteImages* images);

    std::unique_ptr<QGraphicsPixmapItem> ghostImage;
    std::unique_ptr<QGraphicsRectItem> ghostFootprint;
    bool ghostWasValid = true;

    QGraphicsScene* scene;
    int zoneWidth = 0;
    int zoneHeight = 0;
    int hoveredX = -1;
    int hoveredY = -1;

    std::vector<QGraphicsItem*> collisionItems;
    bool collisionVisible = true;

    bool isDrawing = false;
    int lastDrawnX = -1;
    int lastDrawnY = -1;

    bool isPanning = false;
    QPoint lastPanPosition;
};

#pragma once

#include <QGraphicsView>

#include "common/map/MapData.h"

class QGraphicsItem;
class QGraphicsScene;
class QMouseEvent;

class WorldMapView: public QGraphicsView {
    Q_OBJECT

public:
    explicit WorldMapView(QWidget* parent = nullptr);

    void showWorld(const WorldMap& map);

signals:

    void zoneActivated(MapZone zone);

protected:
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:

    QGraphicsItem* zoneItemAt(const QPoint& windowPosition) const;

    QGraphicsScene* world;
};

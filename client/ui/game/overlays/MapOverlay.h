#ifndef MAP_OVERLAY_H
#define MAP_OVERLAY_H

#include <QWidget>
#include <memory>

#include "common/map/MapData.h"
#include "common/snapshots/Snapshot.h"

// Mapa general (M): zonas del WorldMap y posiciones en tiempo real.
class MapOverlay: public QWidget {
    Q_OBJECT
public:
    explicit MapOverlay(QWidget* parent = nullptr);
    void setData(std::shared_ptr<const WorldMap> world, const Snapshot& snapshot);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::shared_ptr<const WorldMap> world_;
    Snapshot snapshot_;
};

#endif  // MAP_OVERLAY_H

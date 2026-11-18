#pragma once

#include <QGraphicsView>

#include "common/map/MapData.h"

class QGraphicsItem;
class QGraphicsScene;
class QMouseEvent;

// El mapa mundi: una vista de pájaro con las zonas exteriores colocadas unas respecto de otras.
//
// Dibuja un rectángulo por zona, con su nombre, en la posición que tiene en el mundo. Donde dos
// zonas se tocan por un lado dibuja una línea: verde si los bordes coinciden y hay por donde pasar
// caminando, roja si no coinciden (de un lado se puede caminar y del otro no) y gris si no hay
// ninguna abertura.
//
// Es solo para mirar: las zonas vienen ya distribuidas y no se pueden mover. Igual que ZoneView, no
// modifica el mapa.
class WorldMapView: public QGraphicsView {
    Q_OBJECT

public:
    explicit WorldMapView(QWidget* parent = nullptr);

    // Borra lo que hubiera dibujado y dibuja el mapa mundi del mundo recibido.
    void showWorld(const WorldMap& map);

signals:
    // El usuario hizo doble click sobre la zona (para abrir su pestaña).
    void zoneActivated(MapZone zone);

protected:
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    // La zona dibujada bajo esa posición de la ventana, o nada.
    QGraphicsItem* zoneItemAt(const QPoint& windowPosition) const;

    QGraphicsScene* world;
};

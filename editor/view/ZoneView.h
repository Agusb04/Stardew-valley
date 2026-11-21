#pragma once

#include <QGraphicsView>
#include <QPixmap>
#include <vector>

#include "common/map/MapData.h"

class QGraphicsScene;
class QEvent;
class QGraphicsItem;
class QGraphicsPixmapItem;
class QGraphicsRectItem;
class SpriteImages;
class TileAtlas;
class Tileset;
class QMouseEvent;
class QPoint;
class QWheelEvent;

// El panel que dibuja UNA zona del mapa (la granja, la cabaña, un piso de la mazmorra...).
//
// Es solo la "vista": mira los datos de la zona y los dibuja, pero no los modifica.
//   - suelo:      el dibujo del tile del tileset de suelo (o un cuadrado de color si no se pudo
//                 cargar la imagen)
//   - objetos:    el dibujo del tile del tileset de objetos (o un círculo oscuro, igual)
//   - colisión:   un velo rojo sobre las celdas bloqueadas
//   - marcadores: un cuadrito con una letra (P puerta, E escalera, H cabaña, C cama, N NPC)
// Si se deja el mouse quieto sobre un marcador, aparece un texto que explica qué es.
//
// Además avisa dónde está el mouse y dónde se hizo click, pero en CELDAS y no en píxeles
// (la celda (0, 0) es la de arriba a la izquierda). Quien use esta vista recibe esos avisos con
// las "señales" cellHovered y cellClicked, y decide qué hacer con ellos.
//
// QGraphicsView es la "ventanita con scroll" de Qt, y QGraphicsScene es el "lienzo" donde se
// ponen las figuras que se van a mostrar dentro de esa ventanita.
class ZoneView: public QGraphicsView {
    // Q_OBJECT le avisa a Qt que esta clase tiene señales (ver más abajo).
    Q_OBJECT

public:
    explicit ZoneView(QWidget* parent = nullptr);

    // El "fantasma": el dibujo de un sprite que sigue al mouse mientras se elige dónde ponerlo. Se
    // muestra con su esquina de ABAJO a la izquierda en la celda (cellX, cellY), semitransparente.
    // Si `valid` es false (la posición no sirve) se pinta en rojo. El recuadro marca las celdas que
    // ocuparía.
    void showGhost(const QPixmap& image, int widthCells, int heightCells, int cellX, int cellY,
                   bool valid);

    // Saca el fantasma de la vista.
    void hideGhost();

    // Muestra u oculta el velo rojo de las celdas bloqueadas (la capa de colisión). Se mantiene
    // aunque se vuelva a dibujar la zona.
    void setCollisionVisible(bool visible);

    // Borra lo que hubiera dibujado y dibuja la zona recibida, usando las imágenes de los tilesets
    // y de los sprites. Cualquiera puede ser nullptr o no estar cargado: en ese caso se dibujan
    // formas y colores de reemplazo.
    void showZone(const Zone& zone, const TileAtlas* groundTiles, const Tileset* objectTiles,
                  const SpriteImages* spriteImages);

signals:
    // Una señal es un aviso que la vista "emite" y que otras partes del programa pueden escuchar
    // (conectándose a ella). La vista no sabe quién escucha ni qué hace con el aviso.

    // El mouse pasó a otra celda. Si salió de la zona, x e y valen -1.
    void cellHovered(int x, int y);

    // Se apretó el botón izquierdo sobre la celda (x, y) de la zona. Empieza una "pasada".
    // (Con el botón del medio apretado y arrastrando, la vista se mueve y no avisa nada.)
    void cellClicked(int x, int y);

    // Con el botón izquierdo apretado, el mouse pasó a la celda (x, y). Solo avisa una vez por
    // celda, y solo mientras dure la pasada que empezó con cellClicked.
    void cellDragged(int x, int y);

    // Se soltó el botón izquierdo: terminó la pasada.
    void strokeFinished();

protected:
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

    // Con Ctrl + rueda del mouse se acerca o se aleja; la rueda sola hace scroll.
    void wheelEvent(QWheelEvent* event) override;

private:
    // Dibuja un objeto grande colocado (un sprite) a su tamaño real, pegado a la esquina de abajo a
    // la izquierda de la zona que ocupa. Si el sprite no existe en la tabla o no se encuentra su
    // imagen, dibuja en su lugar un recuadro rosa.
    void addSprite(const PlacedSprite& sprite, const SpriteImages* images);

    // Dibuja la imagen de un tile (16x16) en la celda cuya esquina de arriba a la izquierda es
    // (left, top), agrandada al tamaño de la celda.
    void addTileImage(const QPixmap& image, qreal left, qreal top);

    // Convierte una posición de la ventana (en píxeles) en la celda de la zona que hay debajo.
    // Devuelve false si esa posición cae fuera de la zona.
    bool cellAt(const QPoint& windowPosition, int& x, int& y) const;

    // Dibuja el marcador de un comerciante con su sprite. Devuelve false si no se pudo (no hay
    // sprite o imagen), para que se dibuje la cajita de siempre.
    bool addNpcSprite(const Marker& marker, const SpriteImages* images);

    // Las piezas del fantasma (nullptr si no hay fantasma) y si el último dibujo era válido.
    QGraphicsPixmapItem* ghostImage = nullptr;
    QGraphicsRectItem* ghostFootprint = nullptr;
    bool ghostWasValid = true;

    QGraphicsScene* scene;  // el lienzo; Qt lo borra solo porque este panel es su "padre"
    int zoneWidth = 0;      // tamaño de la zona dibujada, en celdas
    int zoneHeight = 0;
    int hoveredX = -1;  // última celda avisada con cellHovered, para no repetir el aviso
    int hoveredY = -1;

    // Los velos rojos de colisión que hay dibujados, para poder mostrarlos u ocultarlos sin
    // volver a dibujar toda la zona.
    std::vector<QGraphicsItem*> collisionItems;
    bool collisionVisible = true;

    // Para saber si hay una pasada en curso (botón izquierdo apretado) y por qué celda iba.
    bool isDrawing = false;
    int lastDrawnX = -1;
    int lastDrawnY = -1;

    // Para mover la vista arrastrando con el botón del medio (el izquierdo queda para editar).
    bool isPanning = false;
    QPoint lastPanPosition;
};

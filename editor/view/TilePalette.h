#pragma once

#include <QPixmap>
#include <QSize>
#include <QWidget>
#include <functional>

class QMouseEvent;
class QPaintEvent;
class Tileset;

// El panel donde se elige con qué dibujo (tile) se va a pintar.
//
// Muestra la imagen completa de un tileset, agrandada al doble para que se vea mejor. Al hacer
// click sobre un cuadradito queda elegido (se lo marca con un borde amarillo) y el panel avisa
// con la señal tileSelected, indicando el número de ese tile.
class TilePalette: public QWidget {
    Q_OBJECT

public:
    // `tileset` tiene que seguir existiendo mientras exista el panel (el panel no lo borra).
    explicit TilePalette(const Tileset* tileset, QWidget* parent = nullptr);

    int selectedTile() const { return selected; }
    void setSelectedTile(int index);

    // Para esconder tiles que no se deben poder elegir (por ejemplo, los objetos de la hoja de la
    // mazmorra, que ahora son sprites): `offered` recibe la posición del tile en la hoja (desde 1)
    // y dice si se ofrece. Los que no se ofrecen se ven atenuados y el click sobre ellos no hace
    // nada.
    void setOfferedFilter(std::function<bool(int)> offered);

    QSize sizeHint() const override;

signals:
    // Se eligió el tile con ese número (el 1 es el de arriba a la izquierda).
    void tileSelected(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    const Tileset* tileset;
    QPixmap enlargedSheet;  // la imagen del tileset ya agrandada, para no agrandarla en cada dibujo
    int selected = 1;
    std::function<bool(int)> isOffered;  // vacío = se ofrecen todos
};

#include "editor/view/TilePalette.h"

#include <QColor>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>

#include "editor/view/Tileset.h"

namespace {

// Cuántas veces se agranda el tileset al mostrarlo en la paleta.
constexpr int ZOOM = 2;

}  // namespace

TilePalette::TilePalette(const Tileset* tileset, QWidget* parent):
        QWidget(parent),
        tileset(tileset),
        enlargedSheet(tileset->sheet().scaled(tileset->sheet().size() * ZOOM, Qt::IgnoreAspectRatio,
                                              Qt::FastTransformation)) {}

void TilePalette::setSelectedTile(int index) {
    selected = index;
    update();  // pide volver a dibujar el panel
}

QSize TilePalette::sizeHint() const { return enlargedSheet.size(); }

void TilePalette::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(45, 45, 45));
    painter.drawPixmap(0, 0, enlargedSheet);

    // Una grilla finita para ver dónde empieza y termina cada tile.
    const int cell = Tileset::TILE_SIZE * ZOOM;
    painter.setPen(QPen(QColor(255, 255, 255, 40)));
    for (int column = 0; column <= tileset->columns(); ++column) {
        painter.drawLine(column * cell, 0, column * cell, tileset->rows() * cell);
    }
    for (int row = 0; row <= tileset->rows(); ++row) {
        painter.drawLine(0, row * cell, tileset->columns() * cell, row * cell);
    }

    // El tile elegido, con un borde amarillo.
    const int position = selected - 1;
    const int column = position % tileset->columns();
    const int row = position / tileset->columns();
    painter.setPen(QPen(QColor(255, 220, 0), 2));
    painter.drawRect(column * cell + 1, row * cell + 1, cell - 2, cell - 2);
}

void TilePalette::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }
    const int cell = Tileset::TILE_SIZE * ZOOM;
    const int column = event->pos().x() / cell;
    const int row = event->pos().y() / cell;
    if (column < 0 || row < 0 || column >= tileset->columns() || row >= tileset->rows()) {
        return;  // click fuera de la imagen
    }
    selected = row * tileset->columns() + column + 1;
    update();
    emit tileSelected(selected);
}

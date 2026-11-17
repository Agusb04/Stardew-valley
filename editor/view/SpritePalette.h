#pragma once

#include <QString>
#include <QWidget>

#include "common/map/SpriteCatalog.h"

class QLabel;
class QListWidget;
class QListWidgetItem;
class SpriteImages;

// El panel con los sprites de UNA categoría (por ejemplo, todos los árboles), cada uno con su
// miniatura. Al elegir uno se muestra grande, con su nombre, cuánto lugar ocupa en el mapa y dónde
// está su puerta (si tiene). La paleta tiene un panel de estos por cada categoría, y cada uno es
// una pestaña.
//
// Al elegir un sprite, el panel avisa con la señal spriteSelected para que la ventana lo use al
// colocar objetos en el mapa.
class SpritePalette: public QWidget {
    Q_OBJECT

public:
    // `images` tiene que seguir existiendo mientras exista el panel (el panel no lo borra).
    SpritePalette(const SpriteImages* images, SpriteCategory category, QWidget* parent = nullptr);

    // Deja la lista sin ningún sprite elegido y vacía la vista grande. No emite spriteSelected.
    void clearSelection();

signals:
    // Se eligió el sprite con ese id (ver SpriteCatalog.h).
    void spriteSelected(const QString& id);

private:
    // Muestra grande el sprite elegido y su información.
    void showSprite(QListWidgetItem* item);

    const SpriteImages* images;
    QListWidget* list;
    QLabel* preview;
    QLabel* info;
};

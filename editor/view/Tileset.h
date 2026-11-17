#pragma once

#include <QHash>
#include <QImage>
#include <QPixmap>
#include <QString>
#include <cstdint>

// Un tileset es una imagen grande hecha de muchos cuadraditos (tiles) de 16x16 píxeles, puestos en
// una grilla: pasto, tierra, piedra, muebles, etc.
//
// El mapa no guarda imágenes, solo NÚMEROS. Esta clase sabe a qué cuadradito de la imagen
// corresponde cada número: se cuenta de izquierda a derecha y de arriba hacia abajo, empezando en
// el 1 (el cuadradito de arriba a la izquierda es el 1). El número 0 significa "vacío" y no
// corresponde a ningún cuadradito.
class Tileset {
public:
    // Lado de cada tile en la imagen, en píxeles.
    static constexpr int TILE_SIZE = 16;

    // Carga la imagen del archivo. Si no se puede cargar, isLoaded() devuelve false.
    explicit Tileset(const QString& imagePath);

    bool isLoaded() const { return !image.isNull(); }

    // Cuántos tiles hay a lo ancho y a lo alto de la imagen.
    int columns() const { return image.width() / TILE_SIZE; }
    int rows() const { return image.height() / TILE_SIZE; }

    // La imagen completa, con todos los tiles.
    const QPixmap& sheet() const { return sheetPixmap; }

    // El cuadradito correspondiente a ese número. Devuelve una imagen vacía si el número es 0 o
    // se pasa del final de la imagen.
    QPixmap tile(int index) const;

    // El número del primer tile que tiene algo dibujado (muchos cuadraditos de la imagen son
    // transparentes). Sirve para elegir un tile inicial razonable.
    int firstUsedTile() const;

private:
    // ¿El tile es completamente transparente?
    bool isTileEmpty(int index) const;

    QImage image;
    QPixmap sheetPixmap;
    // Los tiles ya recortados, guardados para no recortarlos cada vez que se dibuja uno.
    mutable QHash<int, QPixmap> cache;
};

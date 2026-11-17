#pragma once

#include <QHash>
#include <QPixmap>
#include <QString>

#include "common/map/SpriteCatalog.h"

// Las imágenes de los sprites: abre cada archivo de imagen una sola vez y recorta de ahí el dibujo
// de cada sprite. Lo comparten el mapa (para dibujar los objetos colocados) y la paleta (para
// mostrarlos en la lista).
class SpriteImages {
public:
    // assetsDir es la carpeta assets de donde se cargan las imágenes.
    explicit SpriteImages(const QString& assetsDir): assetsDir(assetsDir) {}

    // El dibujo completo de un sprite, a su tamaño real en píxeles. Devuelve una imagen vacía si
    // el archivo no se encuentra.
    QPixmap pixmap(const SpriteDefinition& sprite) const;

private:
    QString assetsDir;
    // Imágenes ya abiertas y dibujos ya recortados, para no repetir el trabajo. "mutable" porque
    // llenar la caché no cambia lo que la clase devuelve, solo la hace más rápida.
    mutable QHash<QString, QPixmap> sheets;
    mutable QHash<QString, QPixmap> cropped;
};

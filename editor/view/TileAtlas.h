#pragma once

#include <QPixmap>
#include <QString>
#include <memory>
#include <vector>

#include "editor/view/Tileset.h"

// Todas las hojas de tiles de suelo juntas, con la numeración seguida que define TileSheets.h.
//
// El mapa guarda un número por celda (por ejemplo 300). Esta clase sabe a qué hoja y a qué
// cuadradito de esa hoja corresponde ese número, y devuelve su dibujo.
class TileAtlas {
public:
    // Carga las imágenes de todas las hojas de suelo desde la carpeta assets.
    explicit TileAtlas(const QString& assetsDir);

    // Hay al menos la primera hoja (la de suelo), que es la que usan los mapas más viejos. Las
    // demás pueden faltar: sus tiles simplemente no se dibujan.
    bool isLoaded() const;

    // La imagen de la hoja número `sheetIndex` (en el orden de groundTileSheets()).
    const Tileset& sheetImage(std::size_t sheetIndex) const { return *images[sheetIndex]; }

    // El dibujo del tile con ese número global. Devuelve una imagen vacía si el número es 0, no
    // corresponde a ninguna hoja, o la imagen de su hoja no se pudo cargar.
    QPixmap tile(int globalNumber) const;

    // El número global del primer tile con algo dibujado de la primera hoja.
    int firstUsedTile() const;

private:
    std::vector<std::unique_ptr<Tileset>> images;  // una por hoja, en el mismo orden que la tabla
};

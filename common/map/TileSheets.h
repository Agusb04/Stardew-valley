#pragma once

#include <string>
#include <vector>

// Cuántos píxeles mide el lado de cada tile en las hojas de tiles.
inline constexpr int TILE_SHEET_TILE_PIXELS = 16;

// Una hoja de tiles: una imagen hecha de cuadraditos de 16x16 píxeles puestos en una grilla.
//
// El mapa no guarda dibujos sino NÚMEROS de tile, y todas las hojas de suelo comparten una misma
// numeración seguida: la primera hoja ocupa los números 1 a 256, la siguiente sigue desde el 257,
// y así. Con el número se sabe de qué hoja es el tile y cuál es dentro de ella.
//
// IMPORTANTE: los números ya guardados en los mapas dependen del orden y del tamaño de estas hojas.
// Una hoja nueva se agrega SIEMPRE AL FINAL de la lista; nunca se reordenan ni se sacan (hay un
// test que lo vigila).
struct TileSheet {
    std::string id;    // identificador interno
    std::string name;  // nombre para mostrar en la paleta
    std::string file;  // imagen, relativa a la carpeta assets
    int columns;       // cuántos tiles hay a lo ancho y a lo alto de la imagen
    int rows;
    int firstTile;  // número (global) del primer tile de la hoja

    int tileCount() const { return columns * rows; }
};

// Las hojas de suelo, en el orden de su numeración.
const std::vector<TileSheet>& groundTileSheets();

// La hoja a la que pertenece ese número de tile, o nullptr si el número es 0 ("vacío") o no
// corresponde a ninguna hoja.
const TileSheet* sheetOfTile(int tile);

// La posición del tile dentro de su hoja, empezando en 1 (el de arriba a la izquierda), a partir
// de su número global.
int localTileIndex(const TileSheet& sheet, int tile);

// ¿Se ofrece este tile en la paleta? En las hojas de suelo se ofrecen todos. En la hoja de la
// mazmorra solo se ofrecen las paredes y los suelos: lo demás (portones, escalera, cofres,
// pociones...) pasó a ser un sprite. Los tiles que no se ofrecen siguen teniendo su número y se
// siguen dibujando si algún mapa viejo los tiene; solo ya no se pueden elegir para pintar.
// `localIndex` es la posición del tile dentro de la hoja, empezando en 1.
bool isTileOffered(const TileSheet& sheet, int localIndex);

// El número global de un tile, a partir de su hoja y su posición dentro de ella (empezando en 1).
int globalTileNumber(const TileSheet& sheet, int localIndex);

#pragma once

#include <cstdint>
#include <vector>

// Muebles que vende Robin. Cada uno es un ítem decorativo (ItemId 516 a 543) que se dibuja con un
// sprite del catálogo del editor, así el mueble comprado se ve igual que el del mapa.
struct FurnitureDef {
    uint16_t itemId;
    const char* spriteId;    // id en el SpriteCatalog
    const char* name;        // nombre para el jugador
    const char* key;         // clave de precio en config/game.toml
    const char* productKey;  // clave del producto en la tienda de Robin
    bool rotatable;          // se ve distinto al espejarlo: la R lo gira 90 grados
    int price;               // precio de compra por defecto
    int baseDepth;           // filas de piso que ocupa cuando está de frente
};

// Celdas de piso que bloquea el mueble (el resto del sprite se puede pasar por detrás).
struct FurnitureBase {
    int width;
    int depth;
};

const std::vector<FurnitureDef>& furnitureCatalog();
const FurnitureDef* findFurniture(uint16_t itemId);
bool isFurniture(uint16_t itemId);

// Girado 90 grados el sprite intercambia ancho y alto, y la base lo acompaña.
FurnitureBase furnitureBase(const FurnitureDef& furniture, bool rotated);

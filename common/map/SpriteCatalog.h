#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/model/Direction.h"
#include "common/constants/model/MapZone.h"
#include "common/map/MapData.h"

// Cuántos píxeles de un sprite equivalen a una celda del mapa.
inline constexpr int SPRITE_CELL_PIXELS = 16;

// Los grupos en que se organizan los sprites en la paleta del editor.
enum class SpriteCategory : uint8_t {
    BUILDINGS,
    DOORS,
    STAIRS,
    BEDS,
    TREES,
    BUSHES,
    DECORATION,
    SIGNS,
    FENCES,
    NPCS,
    DUNGEON_OBJECTS,
    TRAPS
};

// Nombre en español de una categoría, para mostrar en la paleta.
std::string spriteCategoryName(SpriteCategory category);

// La "ficha" de un sprite: dónde está su imagen y cuánto lugar ocupa en el mapa.
//
// Un sprite es un dibujo completo de un objeto (un árbol, una farola, una casa), recortado de una
// imagen más grande. El mapa no guarda el dibujo sino solo el `id` del sprite, y esta tabla dice
// cómo encontrarlo y qué tamaño tiene. Para agregar un sprite nuevo basta con sumar una línea en
// SpriteCatalog.cpp.
//
// El sprite se dibuja a su tamaño real en píxeles, pegado a la esquina de ABAJO a la izquierda de
// la zona rectangular que ocupa en el mapa (su "huella"). Por eso un árbol de 34 píxeles de alto,
// que ocupa 3 filas de celdas, se ve "apoyado" en la fila de abajo.
struct SpriteDefinition {
    std::string id;    // identificador estable que se guarda en el archivo del mapa
    std::string name;  // nombre para mostrar en la paleta
    SpriteCategory category;

    std::string sheet;  // imagen de donde se recorta, relativa a la carpeta assets
    int sourceX;        // rectángulo del sprite dentro de la imagen, en píxeles
    int sourceY;
    int sourceWidth;
    int sourceHeight;

    // Cuántas veces se repite el recorte a lo ancho y a lo alto para formar el sprite. Casi todos
    // valen 1. Sirve para armar un dibujo más grande con un trozo que encaja consigo mismo: por
    // ejemplo, una escalera larga es el trozo de escalera apilado varias veces.
    int repeatX = 1;
    int repeatY = 1;

    int widthCells;  // cuántas celdas ocupa en el mapa (se redondea hacia arriba)
    int heightCells;

    // Para edificios: la celda de la puerta, contada desde la esquina de arriba a la izquierda de
    // la huella. -1 en ambas si el sprite no tiene puerta.
    int doorCellX = -1;
    int doorCellY = -1;

    // Cuántas filas de abajo de la huella bloquean el paso. 0 = toda la huella (lo normal). Un
    // árbol solo bloquea el tronco (la fila de abajo): se puede caminar por detrás de las hojas.
    int blockedRows = 0;

    // Para los lanzallamas: hacia dónde tiran fuego. Un lanzallamas ocupa UNA celda y solo se puede
    // colocar sobre una celda bloqueada (una pared): el fuego sale hacia la celda de al lado en esa
    // dirección, que tiene que ser piso. No bloquea nada por sí mismo: la pared ya lo hace.
    std::optional<Direction> flameDirection;

    // Para los pinchos del suelo: una celda de piso por la que se sigue caminando (no bloquea). En
    // la mazmorra, cada pincho colocado es una trampa de pinchos en ese lugar.
    bool isSpikes = false;

    bool hasDoor() const { return doorCellX >= 0 && doorCellY >= 0; }

    // Para edificios con puerta: la puerta entra al interior del edificio de la zona donde se
    // coloca (la cabaña de los jugadores en la granja, la cabaña de Pierre en la zona de
    // Pierre...). Ese interior lo dice el catálogo de zonas (ZoneInfo::building), no el sprite. Al
    // colocar el edificio, el editor crea solo el marcador de la puerta con ese destino.
    bool leadsToBuilding = false;

    // Para sprites que representan un marcador del mapa (una puerta, una escalera, una cama o un
    // comerciante): el marcador que se crea solo al colocar el sprite. Las puertas y escaleras
    // sueltas no saben a dónde llevan (leadsToBuilding en false): el editor se lo pregunta al
    // usuario al colocarlas. Una puerta o escalera tiene también doorCellX/doorCellY, la celda de
    // abajo de su dibujo, que es donde queda el marcador y la que necesita espacio libre enfrente.
    std::optional<MarkerType> createsMarker;
    std::optional<NpcType> npcType;  // si createsMarker es NPC: cuál de los comerciantes

    // Es el edificio de una zona exterior (una cabaña, la tienda, el centro comunitario): al
    // colocarlo, el editor también crea el marcador que dice dónde está el edificio (en la esquina
    // de arriba a la izquierda de su huella).
    bool isCabin = false;
};

// Todos los sprites que se pueden colocar, en el orden en que se muestran en la paleta.
const std::vector<SpriteDefinition>& allSprites();

// El sprite con ese id, o nullptr si no existe.
const SpriteDefinition* findSprite(const std::string& id);

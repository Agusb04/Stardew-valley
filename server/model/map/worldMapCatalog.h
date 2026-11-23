#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>

#include "common/config/game_config.h"
#include "common/map/MapData.h"

// No se pudo dar el mundo pedido: el id no es válido, el archivo no existe, está mal formado o no
// es un mundo jugable.
class MapLoadError: public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Los mundos que el servidor puede jugar. El `mapId` que manda el cliente al crear la partida es el
// nombre del archivo (sin `.toml`) dentro de la carpeta de mundos de la config. Un mundo se lee y
// se valida UNA vez y después lo comparten todas las partidas que lo usan (es de solo lectura).
class WorldMapCatalog {
public:
    // maxPlayers es el tope de jugadores del servidor: el validador exige una cama por jugador, así
    // que un mundo aceptado sirve para cualquier partida que cree el servidor.
    WorldMapCatalog(const MapsConfig& config, std::size_t maxPlayers);

    // El id que se va a usar de verdad: vacío o "default" es el mundo por defecto de la config.
    std::string resolveId(const std::string& mapId) const;

    // Devuelve el mundo (lo carga y valida la primera vez). Lanza MapLoadError.
    std::shared_ptr<const WorldMap> get(const std::string& mapId);

    // Solo letras, números, guion y guion bajo: el id forma parte de una ruta de archivo, así que
    // no puede llevar barras ni puntos (evita salirse de la carpeta de mundos).
    static bool isValidId(const std::string& mapId);

private:
    static constexpr std::size_t MAX_ID_LENGTH = 32;

    MapsConfig config;
    std::size_t maxPlayers;
    std::mutex mtx;
    std::unordered_map<std::string, std::shared_ptr<const WorldMap>> loaded;
};

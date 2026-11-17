#pragma once

#include <string>

#include "common/map/MapData.h"

// Crea el mundo con el que arranca el editor cuando el usuario elige "Nuevo mundo".
//
// Es una estructura mínima: ya están las 13 zonas del catálogo (ZoneCatalog.h: las 7 exteriores y
// las 6 interiores) y los 10 niveles de la mazmorra, cada una con su tamaño, sin dibujos y con el
// borde bloqueado para que nadie pueda salirse caminando. NO trae marcadores (puertas, camas,
// comerciantes...): los tiene que poner el usuario, y el validador le va diciendo cuáles faltan.
//
// Las zonas exteriores vienen colocadas en el mapa mundi en una cuadrícula de 3 columnas, en el
// orden del catálogo, pegadas por los lados. Como el borde de cada zona está bloqueado, no se puede
// pasar de una a otra caminando hasta que el usuario abra pasos en los bordes.
//
// Los tamaños de las zonas salen del catálogo; cada nivel de la mazmorra mide 31x31 celdas
// (equivale a los 500 de MapLayout.h a razón de 16 unidades por celda).
WorldMap createNewWorld(const std::string& name);

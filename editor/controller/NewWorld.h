#pragma once

#include <string>

#include "common/map/MapData.h"

// Crea el mundo con el que arranca el editor cuando el usuario elige "Nuevo mundo".
//
// Es una estructura mínima: ya están las 5 zonas (granja, cabaña, mercado, centro comunitario y la
// mazmorra con sus 10 niveles), cada una con su tamaño, sin dibujos y con el borde bloqueado para
// que nadie pueda salirse caminando. NO trae marcadores (puertas, camas, comerciantes...): los
// tiene que poner el usuario, y el validador le va diciendo cuáles faltan.
//
// Los tamaños equivalen a los de MapLayout.h (el que usa el servidor hoy), pasados a celdas: granja
// 62x62, mercado 50x50, centro comunitario 38x38 y cada nivel de la mazmorra 31x31. La cabaña mide
// 16x12 y no sale de ahí.
WorldMap createNewWorld(const std::string& name);

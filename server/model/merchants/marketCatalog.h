#ifndef MARKET_CATALOG_H
#define MARKET_CATALOG_H

#include <cstdint>

#include "server/model/merchants/merchant.h"

// Construye los catálogos fijos de los NPC del mercado.
// Los precios no viven acá: se resuelven desde GameConfig al consultar/ofertar.
namespace MarketCatalog {

Merchant marnie();
Merchant clint();
Merchant pierre();
Merchant robin(uint32_t day);

}  // namespace MarketCatalog

#endif  // MARKET_CATALOG_H

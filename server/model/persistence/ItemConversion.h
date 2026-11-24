#ifndef ITEM_CONVERSION_H
#define ITEM_CONVERSION_H

#include "server/contracts/persistence/SaveData.h"
#include "server/contracts/persistence/SaveError.h"
#include "server/model/entities/item.h"

namespace ItemConversion {

inline ItemSave toSave(const ItemStack& stack) {
    ItemSave save{};
    save.id = stack.item.id;
    save.name = stack.item.name;
    save.type = static_cast<uint8_t>(stack.item.type);
    save.isTool = stack.item.isTool;
    save.quality = static_cast<uint8_t>(stack.item.quality);
    save.quantity = stack.quantity;
    return save;
}

// Lanza SaveError si la cantidad no es válida: un guardado no puede crear pilas imposibles.
inline ItemStack fromSave(const ItemSave& save) {
    if (save.quantity == 0 || save.quantity > ItemStack::MAX_STACK) {
        throw SaveError("Guardado inválido: cantidad de ítem fuera de rango");
    }
    ItemStack stack{};
    stack.item.id = save.id;
    stack.item.name = save.name;
    stack.item.type = static_cast<decltype(stack.item.type)>(save.type);
    stack.item.isTool = save.isTool;
    stack.item.quality = static_cast<QualityLevel>(save.quality);
    stack.quantity = save.quantity;
    return stack;
}

}  // namespace ItemConversion

#endif  // ITEM_CONVERSION_H

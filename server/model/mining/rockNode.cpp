#include "server/model/mining/rockNode.h"

#include <random>

RockNode::RockNode(uint16_t id, MineralType mineral, Position position):
        id(id), mineral(mineral), position(position) {
    configureNodeAttributes();
}

void RockNode::configureNodeAttributes() {
    switch (mineral) {
        case MineralType::COAL:
            requiredHits = 2;  // Poco tiempo
            break;
        case MineralType::LAPIS:
            requiredHits = 4;  // Tiempo medio
            break;
        case MineralType::SILVER:
            requiredHits = 6;  // Tiempo alto
            break;
        case MineralType::GOLD:
            requiredHits = 9;  // Tiempo muy alto
            break;
    }
}

MiningResult RockNode::hit(float playerEffectiveness) {
    MiningResult result;
    result.mineral = mineral;

    if (isMined)
        return result;

    // Se aplica la efectividad del jugador (si vida <= 20%, suma 0.5 por golpe)
    currentHits += static_cast<uint8_t>(1.0f * playerEffectiveness);

    if (currentHits >= requiredHits) {
        isMined = true;

        static std::mt19937 rng(42);
        std::uniform_int_distribution<int> dist(1, 100);
        int roll = dist(rng);

        // Regla: Lapislázuli (15% prob de romperse y perderse)
        if (mineral == MineralType::LAPIS && roll <= 15) {
            result.success = false;
            result.destroyed = true;
            return result;
        }

        // Regla: Plata (10% prob de atraer manada de Orcos)
        if (mineral == MineralType::SILVER && roll <= 10) {
            result.triggeredOrcHorde = true;
        }

        // Éxito de extracción y asignación de precio de venta
        result.success = true;
        switch (mineral) {
            case MineralType::COAL:
                result.sellPrice = 10;
                break;
            case MineralType::LAPIS:
                result.sellPrice = 40;
                break;
            case MineralType::SILVER:
                result.sellPrice = 50;
                break;
            case MineralType::GOLD:
                result.sellPrice = 80;
                break;
        }
    }

    return result;
}
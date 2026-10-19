#include "server/model/mining/rock_node.h"

#include <random>

RockNode::RockNode(uint16_t id, MineralType mineral, float x, float y):
        id(id), mineral(mineral), pos_x(x), pos_y(y) {
    configure_node_attributes();
}

void RockNode::configure_node_attributes() {
    switch (mineral) {
        case MineralType::COAL:
            required_hits = 2;  // Poco tiempo
            break;
        case MineralType::LAPIS:
            required_hits = 4;  // Tiempo medio
            break;
        case MineralType::SILVER:
            required_hits = 6;  // Tiempo alto
            break;
        case MineralType::GOLD:
            required_hits = 9;  // Tiempo muy alto
            break;
    }
}

MiningResult RockNode::hit(float player_effectiveness) {
    MiningResult result;
    result.mineral = mineral;

    if (is_mined)
        return result;

    // Se aplica la efectividad del jugador (si vida <= 20%, suma 0.5 por golpe)
    current_hits += static_cast<uint8_t>(1.0f * player_effectiveness);

    if (current_hits >= required_hits) {
        is_mined = true;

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
            result.triggered_orc_horde = true;
        }

        // Éxito de extracción y asignación de precio de venta
        result.success = true;
        switch (mineral) {
            case MineralType::COAL:
                result.sell_price = 10;
                break;
            case MineralType::LAPIS:
                result.sell_price = 40;
                break;
            case MineralType::SILVER:
                result.sell_price = 50;
                break;
            case MineralType::GOLD:
                result.sell_price = 80;
                break;
        }
    }

    return result;
}
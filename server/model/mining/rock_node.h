#pragma once

#include <cstdint>

#include "server/model/mining/rock_types.h"

class RockNode {
private:
    uint16_t id;
    MineralType mineral;

    float pos_x{0.0f};
    float pos_y{0.0f};

    uint8_t required_hits{1};
    uint8_t current_hits{0};
    bool is_mined{false};

    void configure_node_attributes();

public:
    RockNode(uint16_t id, MineralType mineral, float x, float y);

    // Acción de picar con el Pico
    MiningResult hit(float player_effectiveness);

    // Getters
    uint16_t get_id() const { return id; }
    MineralType get_mineral_type() const { return mineral; }
    float get_pos_x() const { return pos_x; }
    float get_pos_y() const { return pos_y; }
    bool get_is_mined() const { return is_mined; }
};
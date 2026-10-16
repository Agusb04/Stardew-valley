#include "server/model/game_world.h"

GameWorld::GameWorld() = default;

void GameWorld::add_player(uint16_t id, const std::string& name, float start_x, float start_y,
                           uint32_t initial_gold) {
    players.emplace(id, Player(id, name, start_x, start_y, initial_gold));
}

void GameWorld::remove_player(uint16_t id) { players.erase(id); }

Player* GameWorld::get_player(uint16_t id) {
    auto it = players.find(id);
    if (it != players.end()) {
        return &(it->second);
    }
    return nullptr;
}

bool GameWorld::check_all_players_ready() const {
    if (players.empty())
        return false;

    for (const auto& [id, player]: players) {
        if (!player.is_ready_for_next_day()) {
            return false;
        }
    }
    return true;
}

void GameWorld::advance_to_next_day() {
    current_day++;
    current_day_time_seconds = 0.0f;

    for (auto& [id, player]: players) {
        // Si el jugador durmio en la cama (no estaba inconsciente) recupera 100% de stats
        bool slept_in_bed = !player.get_is_unconscious();
        player.start_new_day(slept_in_bed);
    }
}

void GameWorld::update_tick(float delta_time) {
    if (players.empty())
        return;

    current_day_time_seconds += delta_time;

    // Verificar si se alcanzo el limite de 14 minutos (2:00 am) o si todos están listos
    if (current_day_time_seconds >= DAY_DURATION_SECONDS || check_all_players_ready()) {
        advance_to_next_day();
    }
}
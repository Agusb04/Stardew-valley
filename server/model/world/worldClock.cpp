#include "server/model/world/worldClock.h"

#include <algorithm>
#include <cmath>

#include "common/config/game_config.h"
#include "server/contracts/persistence/SaveError.h"

WorldClock::WorldClock(float dayDurationSeconds): dayDurationSeconds(dayDurationSeconds) {}

void WorldClock::advance(float deltaTime) { currentDayTimeSeconds += deltaTime; }

void WorldClock::advanceToNextDay() {
    currentDay++;
    currentDayTimeSeconds = 0.0f;
}

bool WorldClock::isDayComplete() const { return currentDayTimeSeconds >= dayDurationSeconds; }

float WorldClock::getSecondsPerGameHour() const { return dayDurationSeconds / GAME_HOURS_PER_DAY; }

uint8_t WorldClock::getHour() const {
    const float secondsPerHour = getSecondsPerGameHour();
    if (secondsPerHour <= 0.0f) {
        return 6;
    }

    const int elapsedHours = static_cast<int>(currentDayTimeSeconds / secondsPerHour);
    return static_cast<uint8_t>((6 + elapsedHours) % 24);
}

uint8_t WorldClock::getMinute() const {
    const float secondsPerHour = getSecondsPerGameHour();
    if (secondsPerHour <= 0.0f) {
        return 0;
    }

    const float elapsedHours = currentDayTimeSeconds / secondsPerHour;
    const float fractionalHour = elapsedHours - std::floor(elapsedHours);
    const int minute = static_cast<int>(fractionalHour * 60.0f);
    return static_cast<uint8_t>(std::clamp(minute, 0, 59));
}

void WorldClock::restore(uint32_t day, float dayTimeSeconds) {
    // `!(a && b)` y no `a || b` negados: así un NaN también se rechaza.
    if (day < 1 || !(dayTimeSeconds >= 0.0f) || !std::isfinite(dayTimeSeconds)) {
        throw SaveError("Guardado inválido: reloj fuera de rango");
    }
    // El guardado de fin de día se toma cuando el reloj ya pasó la duración del día (el tick que
    // dispara el cierre suma de más): se acota en vez de rechazar una partida válida.
    currentDay = day;
    currentDayTimeSeconds = std::min(dayTimeSeconds, dayDurationSeconds);
}

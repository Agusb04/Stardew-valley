#pragma once

#include <cstdint>

class WorldClock {
public:
    explicit WorldClock(float dayDurationSeconds);

    void advance(float deltaTime);
    void advanceToNextDay();
    bool isDayComplete() const;

    uint32_t getCurrentDay() const { return currentDay; }
    float getDayTimeSeconds() const { return currentDayTimeSeconds; }
    uint8_t getHour() const;
    uint8_t getMinute() const;

    // Persistencia: restaura el día y el segundo del día.
    // Lanza SaveError si el día es 0 o el segundo del día no está en [0, duración del día].
    void restore(uint32_t day, float dayTimeSeconds);

private:
    float getSecondsPerGameHour() const;

    float dayDurationSeconds;
    float currentDayTimeSeconds{0.0f};
    uint32_t currentDay{1};
};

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

private:
    float getSecondsPerGameHour() const;

    float dayDurationSeconds;
    float currentDayTimeSeconds{0.0f};
    uint32_t currentDay{1};
};

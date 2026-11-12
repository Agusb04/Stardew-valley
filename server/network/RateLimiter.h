#ifndef RATE_LIMITER_H
#define RATE_LIMITER_H

#include <algorithm>
#include <chrono>

// Token bucket: permite ráfagas de hasta `capacity` operaciones y, sostenidas,
// `refillPerSecond` por segundo. El reloj se inyecta para poder testearlo.
class RateLimiter {
public:
    using Clock = std::chrono::steady_clock;

private:
    double capacity;
    double refillPerSecond;
    double tokens;
    Clock::time_point lastRefill;

public:
    RateLimiter(double capacity, double refillPerSecond, Clock::time_point now = Clock::now()):
            capacity(capacity),
            refillPerSecond(refillPerSecond),
            tokens(capacity),
            lastRefill(now) {}

    // Devuelve true y consume un token si la operación está permitida.
    bool allow(Clock::time_point now = Clock::now()) {
        const std::chrono::duration<double> elapsed = now - lastRefill;
        lastRefill = now;
        tokens = std::min(capacity, tokens + elapsed.count() * refillPerSecond);
        if (tokens < 1.0) {
            return false;
        }
        tokens -= 1.0;
        return true;
    }
};

#endif  // RATE_LIMITER_H

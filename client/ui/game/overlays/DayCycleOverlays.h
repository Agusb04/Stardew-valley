#ifndef DAY_CYCLE_OVERLAYS_H
#define DAY_CYCLE_OVERLAYS_H

#include <cstdint>

#include "ui/game/overlays/GamePopup.h"

class QPushButton;

// Confirmación de fin de día y pantalla de victoria.
class EndDayOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit EndDayOverlay(QWidget* parent = nullptr);
    void showDayEnd(uint16_t day);
    void showVictory();

signals:
    void accepted();

private:
    QPushButton* accept = nullptr;
};

// Cartel de espera al dormir: cuántos jugadores ya están acostados. Levantarse cancela.
class SleepOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit SleepOverlay(QWidget* parent = nullptr);
    void setCounts(int sleeping, int total);

signals:
    void wakeRequested();
};

#endif  // DAY_CYCLE_OVERLAYS_H

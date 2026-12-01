#ifndef CHEAT_PANEL_H
#define CHEAT_PANEL_H

#include <cstdint>

#include "ui/game/overlays/GamePopup.h"

// Panel de cheats (F1).
class CheatPanel: public GamePopup {
    Q_OBJECT
public:
    explicit CheatPanel(QWidget* parent = nullptr);

signals:
    void cheatRequested(uint8_t code, uint8_t bundle, int32_t amount);
};

#endif  // CHEAT_PANEL_H

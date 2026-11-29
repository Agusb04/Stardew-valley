#ifndef DEATH_OVERLAY_H
#define DEATH_OVERLAY_H

#include "ui/game/overlays/GamePopup.h"

class QPushButton;

// Pantalla de muerte. En singleplayer permite reaparecer; en multijugador espera al día siguiente.
class DeathOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit DeathOverlay(QWidget* parent = nullptr);
    void setMultiplayer(bool multiplayer);

signals:
    void respawnRequested();

private:
    QPushButton* respawn = nullptr;
};

#endif  // DEATH_OVERLAY_H

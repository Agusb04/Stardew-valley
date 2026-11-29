#ifndef MENU_OVERLAY_H
#define MENU_OVERLAY_H

#include <cstdint>

#include "common/snapshots/Snapshot.h"
#include "ui/game/overlays/GamePopup.h"

class QCheckBox;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;
class QWidget;

// Menú in-game (E / Escape): volúmenes, código multiplayer y salir.
class MenuOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit MenuOverlay(QWidget* parent = nullptr);
    void setGameInfo(const QString& inviteCode, bool multiplayer, bool owner);
    void setAudioVolumes(int soundVolume, int musicVolume);
    void setAppearance(const CharacterAppearance& appearance);

signals:
    void convertRequested(uint8_t maxPlayers);
    void exitRequested();
    void fullscreenToggled(bool enabled);
    void volumesChanged(int sound, int music);

private:
    QSlider* sound = nullptr;
    QSlider* music = nullptr;
    QCheckBox* fullscreen = nullptr;
    QPushButton* convert = nullptr;
    QSpinBox* maxPlayers = nullptr;
    QLabel* inviteLabel = nullptr;
    QWidget* characterBox = nullptr;
};

#endif  // MENU_OVERLAY_H

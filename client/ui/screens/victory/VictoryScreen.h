#ifndef VICTORY_SCREEN_H
#define VICTORY_SCREEN_H

#include <QtGlobal>
#include <cstdint>

#include "ui/screens/BaseScreen.h"

class AudioManager;
class QLabel;
class SpriteButton;

class VictoryScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit VictoryScreen(AudioManager& audioManager, QWidget* parent = nullptr);
    ~VictoryScreen() override = default;

    void setStats(uint16_t day, qint64 elapsedMs);

private slots:
    void newGame();
    void exitApp();

private:
    SpriteButton* newGameButton;
    SpriteButton* exitButton;
    QLabel* congratsLabel;
    QLabel* statsLabel;
};
#endif

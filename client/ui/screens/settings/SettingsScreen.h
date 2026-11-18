#ifndef SETTINGS_SCREEN_H
#define SETTINGS_SCREEN_H

#include "ui/screens/BaseScreen.h"

class AudioManager;

class SettingsScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit SettingsScreen(AudioManager& audioManager, QWidget* parent = nullptr);
    ~SettingsScreen() override = default;
};

#endif  // SETTINGS_SCREEN_H

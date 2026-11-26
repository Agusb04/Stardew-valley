#ifndef SETTINGS_SCREEN_H
#define SETTINGS_SCREEN_H

#include <QCheckBox>
#include <QWidget>

#include "ui/screens/BaseScreen.h"

class AudioManager;

class SettingsScreen: public BaseScreen {
    Q_OBJECT
public:
    explicit SettingsScreen(AudioManager& audioManager, QWidget* parent = nullptr);
    ~SettingsScreen() override = default;
    void onEnter() override;

signals:
    void fullscreenToggled(bool fullscreen);

private slots:
    void onFullscreenToggled(bool checked);

private:
    AudioManager& audioManager;
    QCheckBox* fullscreenCheck = nullptr;
};

#endif

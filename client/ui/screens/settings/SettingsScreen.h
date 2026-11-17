#ifndef SETTINGS_SCREEN_H
#define SETTINGS_SCREEN_H

#include <QCheckBox>
#include <QLabel>
#include <QSettings>
#include <QSlider>
#include <QWidget>

#include "ui/screens/BaseScreen.h"

class SettingsScreen: public BaseScreen {
    Q_OBJECT
public:
    explicit SettingsScreen(QWidget* parent = nullptr);
    void onEnter() override;

signals:
    void settingsChanged();
    void fullscreenToggled(bool fullscreen);

private slots:
    void onVolumeChanged(int value);
    void onMusicChanged(int value);
    void onFullscreenToggled(bool checked);

private:
    QSlider* soundSlider = nullptr;
    QSlider* musicSlider = nullptr;
    QLabel* soundLabel = nullptr;
    QLabel* musicLabel = nullptr;
    QCheckBox* fullscreenCheck = nullptr;
};

#endif

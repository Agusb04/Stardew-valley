#include "SettingsScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>

#include "common/constants/ui/UIConstants.h"

SettingsScreen::SettingsScreen(QWidget* parent): BaseScreen(parent) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    soundLabel = new QLabel("Volumen de sonido:", this);
    soundSlider = new QSlider(Qt::Horizontal, this);
    soundSlider->setRange(0, 100);
    soundSlider->setValue(80);
    connect(soundSlider, &QSlider::valueChanged, this, &SettingsScreen::onVolumeChanged);

    musicLabel = new QLabel("Volumen de música:", this);
    musicSlider = new QSlider(Qt::Horizontal, this);
    musicSlider->setRange(0, 100);
    musicSlider->setValue(80);
    connect(musicSlider, &QSlider::valueChanged, this, &SettingsScreen::onMusicChanged);

    fullscreenCheck = new QCheckBox("Pantalla completa", this);
    QSettings settings("StardewValley", "TP");
    fullscreenCheck->setChecked(settings.value("fullscreen", true).toBool());
    connect(fullscreenCheck, &QCheckBox::toggled, this, &SettingsScreen::onFullscreenToggled);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(60, 60, 60, 60);
    layout->setSpacing(20);
    layout->addWidget(soundLabel);
    layout->addWidget(soundSlider);
    layout->addWidget(musicLabel);
    layout->addWidget(musicSlider);
    layout->addWidget(fullscreenCheck);
    layout->addStretch();

    addBackButtonToLayout(layout, ScreenType::MainMenu);
}

void SettingsScreen::onEnter() {
    // Cargar valores guardados (QSettings o config)
}

void SettingsScreen::onVolumeChanged(int value) {
    soundLabel->setText(QString("Volumen de sonido: %1%").arg(value));
    // Aquí iría el control real de volumen (SDL_mixer o Qt multimedia)
}

void SettingsScreen::onMusicChanged(int value) {
    musicLabel->setText(QString("Volumen de música: %1%").arg(value));
}

void SettingsScreen::onFullscreenToggled(bool checked) {
    QSettings settings("StardewValley", "TP");
    settings.setValue("fullscreen", checked);
    emit fullscreenToggled(checked);
}

#include "SettingsScreen.h"

#include <QLabel>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>
#include <cstdint>

#include "client/audio/AudioManager.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/screens/joinGame/StyledControls.h"
#include "ui/utils/UiTheme.h"
#include "ui/utils/WoodPanel.h"

namespace {
QLabel* createVolumeLabel(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setAlignment(Qt::AlignCenter);
    UiTheme::applyTitle(label, 22);
    return label;
}

QSlider* createVolumeSlider(int value, QWidget* parent) {
    auto* slider = new QSlider(Qt::Horizontal, parent);
    slider->setRange(0, 100);
    slider->setValue(value);
    slider->setFixedWidth(420);
    return slider;
}
}  // namespace

SettingsScreen::SettingsScreen(AudioManager& audioManager, QWidget* parent):
        BaseScreen(parent, &audioManager), audioManager(audioManager) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    auto* panel = new WoodPanel(this);
    panel->setFixedSize(900, 640);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(120, 80, 120, 80);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);
    mainLayout->addStretch();
    mainLayout->addWidget(panel, 0, Qt::AlignCenter);

    auto* controlsLayout = new QVBoxLayout();
    controlsLayout->setAlignment(Qt::AlignCenter);
    controlsLayout->setSpacing(18);

    auto* musicValue =
            createVolumeLabel(QString::number(audioManager.getMusicVolume()) + "%", this);
    auto* musicSlider = createVolumeSlider(audioManager.getMusicVolume(), this);
    musicSlider->setObjectName("musicVolumeSlider");

    auto* soundValue =
            createVolumeLabel(QString::number(audioManager.getSoundVolume()) + "%", this);
    auto* soundSlider = createVolumeSlider(audioManager.getSoundVolume(), this);
    soundSlider->setObjectName("soundVolumeSlider");

    controlsLayout->addWidget(createVolumeLabel("Volumen de música", this), 0, Qt::AlignCenter);
    controlsLayout->addWidget(musicSlider, 0, Qt::AlignCenter);
    controlsLayout->addWidget(musicValue, 0, Qt::AlignCenter);
    controlsLayout->addSpacing(18);
    controlsLayout->addWidget(createVolumeLabel("Volumen de efectos", this), 0, Qt::AlignCenter);
    controlsLayout->addWidget(soundSlider, 0, Qt::AlignCenter);
    controlsLayout->addWidget(soundValue, 0, Qt::AlignCenter);

    connect(musicSlider, &QSlider::valueChanged, this, [&audioManager, musicValue](int value) {
        audioManager.setMusicVolume(static_cast<std::uint8_t>(value));
        QSettings settings("StardewValley", "TP");
        settings.setValue("music_volume", value);
        musicValue->setText(QString::number(value) + "%");
    });
    connect(soundSlider, &QSlider::valueChanged, this, [&audioManager, soundValue](int value) {
        audioManager.setSoundVolume(static_cast<std::uint8_t>(value));
        QSettings settings("StardewValley", "TP");
        settings.setValue("sound_volume", value);
        soundValue->setText(QString::number(value) + "%");
    });

    fullscreenCheck = new StyledCheckBox("Pantalla completa", panel);
    QSettings settings("StardewValley", "TP");
    fullscreenCheck->setChecked(settings.value("fullscreen", true).toBool());
    connect(fullscreenCheck, &StyledCheckBox::toggled, this, &SettingsScreen::onFullscreenToggled);
    controlsLayout->addSpacing(18);
    controlsLayout->addWidget(fullscreenCheck, 0, Qt::AlignCenter);

    panelLayout->addLayout(controlsLayout);
    addBackButtonToLayout(mainLayout, ScreenType::MainMenu);
    mainLayout->addStretch();
}

void SettingsScreen::onEnter() {
    findChild<QSlider*>("musicVolumeSlider")->setValue(audioManager.getMusicVolume());
    findChild<QSlider*>("soundVolumeSlider")->setValue(audioManager.getSoundVolume());
}

void SettingsScreen::onFullscreenToggled(bool checked) {
    QSettings settings("StardewValley", "TP");
    settings.setValue("fullscreen", checked);
    emit fullscreenToggled(checked);
}

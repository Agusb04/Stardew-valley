#include "MenuOverlay.h"

#include <QFormLayout>

#include "settings/ClientSettings.h"
#include "ui/widgets/UiTheme.h"

MenuOverlay::MenuOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Menú");
    setPopupTitle("Menú");
    messageLabel->setVisible(false);

    auto* form = new QFormLayout();
    auto* previewRow = new QHBoxLayout();
    characterBox = createCharacterBox(CharacterAppearance{}, 144);
    previewRow->addWidget(characterBox, 0, Qt::AlignCenter);
    previewRow->addLayout(form);
    content->addLayout(previewRow);

    sound = new QSlider(Qt::Horizontal, this);
    UiTheme::applySlider(sound);
    sound->setRange(0, 100);
    music = new QSlider(Qt::Horizontal, this);
    UiTheme::applySlider(music);
    music->setRange(0, 100);
    form->addRow("Volumen de sonido", sound);
    form->addRow("Volumen de música", music);

    fullscreen = new QCheckBox("Pantalla completa", this);
    UiTheme::applyCheckBox(fullscreen);
    fullscreen->setChecked(ClientSettings::fullscreen());
    form->addRow("Pantalla completa", fullscreen);

    maxPlayers = new QSpinBox(this);
    maxPlayers->setRange(2, 8);
    UiTheme::applyField(maxPlayers);
    maxPlayers->setValue(4);
    maxPlayers->setPrefix("Jugadores máx.: ");
    form->addRow("Nuevo tamaño", maxPlayers);

    convert = new QPushButton("Convertir a multiplayer", this);
    UiTheme::applyButton(convert);
    inviteLabel = new QLabel(this);
    inviteLabel->setVisible(false);
    auto* exit = new QPushButton("Salir de la partida", this);
    UiTheme::applyButton(exit);
    form->addRow(convert);
    form->addRow("Código de invitación", inviteLabel);
    form->addRow(exit);

    connect(convert, &QPushButton::clicked, this,
            [this]() { emit convertRequested(static_cast<uint8_t>(maxPlayers->value())); });
    connect(exit, &QPushButton::clicked, this, &MenuOverlay::exitRequested);
    connect(fullscreen, &QCheckBox::toggled, this, &MenuOverlay::fullscreenToggled);
    connect(sound, &QSlider::valueChanged, this,
            [this]() { emit volumesChanged(sound->value(), music->value()); });
    connect(music, &QSlider::valueChanged, this,
            [this]() { emit volumesChanged(sound->value(), music->value()); });
    resize(720, 480);
}

void MenuOverlay::setAppearance(const CharacterAppearance& appearance) {
    if (characterBox != nullptr) {
        qobject_cast<QLabel*>(characterBox)->setPixmap(characterPixmap(appearance, 144));
    }
}

void MenuOverlay::setAudioVolumes(int soundVolume, int musicVolume) {
    const QSignalBlocker soundBlocker(sound);
    const QSignalBlocker musicBlocker(music);
    sound->setValue(soundVolume);
    music->setValue(musicVolume);
}

void MenuOverlay::setGameInfo(const QString& inviteCode, bool multiplayer, bool owner) {
    convert->setVisible(owner);
    maxPlayers->setVisible(owner);
    convert->setEnabled(!multiplayer);
    maxPlayers->setEnabled(!multiplayer);
    inviteLabel->setVisible(multiplayer && !inviteCode.isEmpty());
    inviteLabel->setText(inviteCode);
}

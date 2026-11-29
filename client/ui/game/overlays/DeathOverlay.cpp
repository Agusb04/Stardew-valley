#include "DeathOverlay.h"

#include "ui/widgets/UiTheme.h"

DeathOverlay::DeathOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Caíste inconsciente");
    setPopupTitle("¡Caíste inconsciente!");
    UiTheme::applyTitle(titleLabel, 22);
    UiTheme::applyLabel(messageLabel, 14);

    respawn = new QPushButton("Reaparecer", this);
    respawn->setFixedSize(300, 60);
    respawn->setCursor(Qt::PointingHandCursor);
    UiTheme::applyButton(respawn, 16);

    content->addWidget(respawn, 0, Qt::AlignCenter);
    connect(respawn, &QPushButton::clicked, this, &DeathOverlay::respawnRequested);
    setMultiplayer(false);
    setFixedSize(760, 480);
}

void DeathOverlay::setMultiplayer(bool multiplayer) {
    if (multiplayer) {
        messageLabel->setText("Vas a reaparecer en la cama al empezar el próximo día, con la "
                              "mitad de vida y energía.\nLos demás jugadores pueden seguir "
                              "jugando.");
        respawn->setVisible(false);
    } else {
        messageLabel->setText("Podés reaparecer en la cama con la mitad de vida y energía.\n"
                              "Conservás tus ítems y tu oro.");
        respawn->setVisible(true);
    }
}

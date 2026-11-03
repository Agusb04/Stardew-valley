#include "LobbyScreen.h"

LobbyScreen::LobbyScreen(QWidget* parent): BaseScreen(parent) {
    QPixmap bg("assets/Menu/SettingsBackground.png");
    QPixmap background = bg.copy(0, 0, bg.width(), bg.height());
    setBackgroundPixmap(background);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);

    // Espacio reservado para los toggles/controles centrales
    mainLayout->addStretch();

    // 3. Botón Volver posicionado abajo a la derecha
    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->addStretch();                                       // 1° Empuja a la derecha
    bottomLayout->addWidget(createBackButton(ScreenType::MainMenu));  // 2° Botón a la derecha

    mainLayout->addLayout(bottomLayout);
}
void LobbyScreen::joinGame() {
    // Lógica para unirse a un juego
}
void LobbyScreen::goBack() { emit requestScreenChange(ScreenType::MainMenu); }

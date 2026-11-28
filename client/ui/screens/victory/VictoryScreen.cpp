#include "VictoryScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>
#include <algorithm>

#include "client/audio/AudioManager.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/ParchmentPanel.h"
#include "ui/utils/SpriteUtils.h"
#include "ui/utils/UiTheme.h"

VictoryScreen::VictoryScreen(AudioManager& audioManager, QWidget* parent):
        BaseScreen(parent, &audioManager) {
    setBackgroundImage(UIPaths::PANORAMA_BG);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);
    mainLayout->addStretch();

    // Tarjeta de pergamino: el mismo marco que los popups del lobby, sobre el fondo panorama.
    auto* card = new ParchmentPanel(this);
    card->setFixedSize(760, 520);
    card->content()->setContentsMargins(50, 32, 50, 32);
    card->content()->setSpacing(10);
    mainLayout->addWidget(card, 0, Qt::AlignCenter);

    auto* logo = new QLabel(card);
    const QPixmap logoPixmap(UIPaths::VICTORY_TEXT);
    logo->setPixmap(logoPixmap.scaled(420, 150, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);

    congratsLabel = new QLabel("¡Felicitaciones! Completaste el juego.", card);
    congratsLabel->setAlignment(Qt::AlignCenter);
    UiTheme::applyTitle(congratsLabel, 22);

    statsLabel = new QLabel(card);
    statsLabel->setAlignment(Qt::AlignCenter);
    UiTheme::applyLabel(statsLabel, 18, true);

    const SpriteUtils::ButtonStateRects newGameRects = SpriteUtils::getLobbyButtonRects(0);
    const SpriteUtils::ButtonStateRects exitRects = SpriteUtils::getLobbyButtonRects(3);
    newGameButton =
            new SpriteButton(UIPaths::LOBBY_BUTTONS, newGameRects.normal, newGameRects.hover,
                             newGameRects.pressed, newGameRects.disabled, card);
    exitButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, exitRects.normal, exitRects.hover,
                                  exitRects.pressed, exitRects.disabled, card);
    newGameButton->setFixedSize(220, 152);
    exitButton->setFixedSize(220, 152);

    auto* buttonsLayout = new QHBoxLayout();
    buttonsLayout->setSpacing(24);
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(newGameButton);
    buttonsLayout->addWidget(exitButton);
    buttonsLayout->addStretch();

    card->content()->addWidget(logo, 0, Qt::AlignCenter);
    card->content()->addWidget(congratsLabel, 0, Qt::AlignCenter);
    card->content()->addWidget(statsLabel, 0, Qt::AlignCenter);
    card->content()->addStretch(1);
    card->content()->addLayout(buttonsLayout);
    card->content()->addStretch(1);

    mainLayout->addStretch();
    addBackButtonToLayout(mainLayout, ScreenType::MainMenu);

    connect(newGameButton, &QPushButton::clicked, this, &VictoryScreen::newGame);
    connect(exitButton, &QPushButton::clicked, this, &VictoryScreen::exitApp);
}

void VictoryScreen::newGame() {
    playUiClick();
    emit requestScreenChange(ScreenType::CreateGame);
}
void VictoryScreen::exitApp() {
    playUiClick();
    emit requestExitApp();
}

void VictoryScreen::setStats(uint16_t day, qint64 elapsedMs) {
    const qint64 totalMinutes = std::max<qint64>(0, elapsedMs / 60000);
    statsLabel->setText(QString("Día %1\nTiempo de juego: %2h %3m")
                                .arg(day)
                                .arg(totalMinutes / 60)
                                .arg(totalMinutes % 60));
}

#include "LobbyScreen.h"

#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <vector>

#include "client/audio/AudioManager.h"
#include "common/constants/lobby/ProtocolLimits.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteLineEdit.h"
#include "ui/utils/SpriteUtils.h"

namespace LobbyScreenConstants {
constexpr int MAX_LENGTH_NAME = ProtocolLimits::MAX_PLAYER_NAME_LENGTH;
constexpr int MAX_LENGTH_INVITE_CODE = ProtocolLimits::MAX_INVITE_CODE_LENGTH;
constexpr int GAMES_LIST_MAX_WIDTH = 520;
}  // namespace LobbyScreenConstants

LobbyScreen::LobbyScreen(AudioManager& audioManager, QWidget* parent):
        BaseScreen(parent, &audioManager) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    nameInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, this);
    nameInput->setPlaceholderText("NOMBRE DE JUGADOR");
    nameInput->setMaxLength(LobbyScreenConstants::MAX_LENGTH_NAME);
    nameInput->setAlignment(Qt::AlignCenter);
    nameInput->setFocusPolicy(Qt::StrongFocus);

    // Las partidas se unen con el código de invitación que muestra quien la creó.
    codeInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, this);
    codeInput->setPlaceholderText("CÓDIGO DE INVITACIÓN");
    codeInput->setMaxLength(LobbyScreenConstants::MAX_LENGTH_INVITE_CODE);
    codeInput->setAlignment(Qt::AlignCenter);
    codeInput->setFocusPolicy(Qt::StrongFocus);

    gamesList = new QListWidget(this);
    gamesList->setMaximumWidth(LobbyScreenConstants::GAMES_LIST_MAX_WIDTH);
    gamesList->setMinimumHeight(120);

    refreshButton = new QPushButton("Actualizar lista", this);

    QPixmap buttonsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    SpriteUtils::ButtonStateRects joinRects =
            SpriteUtils::getGrid3x4Rects(buttonsSheet, 1);  // Fila 1

    joinButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, joinRects.normal, joinRects.hover,
                                  joinRects.pressed, joinRects.disabled, this);
    joinButton->setFixedSize(290, 58);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);

    mainLayout->addStretch(1);

    QVBoxLayout* centerLayout = new QVBoxLayout();
    centerLayout->setSpacing(20);
    centerLayout->addWidget(gamesList, 0, Qt::AlignCenter);
    centerLayout->addWidget(refreshButton, 0, Qt::AlignCenter);
    centerLayout->addWidget(nameInput, 0, Qt::AlignCenter);
    centerLayout->addWidget(codeInput, 0, Qt::AlignCenter);
    centerLayout->addWidget(joinButton, 0, Qt::AlignCenter);

    mainLayout->addLayout(centerLayout);
    mainLayout->addStretch(1);

    addBackButtonToLayout(mainLayout, ScreenType::MainMenu);

    connect(joinButton, &QPushButton::clicked, this, &LobbyScreen::joinGame);
    connect(codeInput, &QLineEdit::returnPressed, this, &LobbyScreen::joinGame);
    connect(refreshButton, &QPushButton::clicked, this, [this]() {
        playUiClick();
        emit refreshRequested();
    });
}

void LobbyScreen::onEnter() {
    emit refreshRequested();
    nameInput->setFocus(Qt::OtherFocusReason);
}

void LobbyScreen::setGames(const std::vector<GameInfo>& games) {
    gamesList->clear();
    for (const GameInfo& game: games) {
        if (game.maxPlayers <= 1) {
            continue;  // Solo mostrar partidas que aceptan más de 1 jugador
        }
        const QString text = QString("%1  (%2)  %3/%4 jugadores")
                                     .arg(QString::fromStdString(game.gameName))
                                     .arg(QString::fromStdString(game.ownerName))
                                     .arg(game.currentPlayers)
                                     .arg(game.maxPlayers);
        gamesList->addItem(text);
    }
}

void LobbyScreen::joinGame() {
    playUiClick();
    const QString playerName = nameInput->text().trimmed();
    nameInput->setErrorState(playerName.isEmpty());

    const QString inviteCode = codeInput->text().trimmed();
    codeInput->setErrorState(inviteCode.isEmpty());

    if (playerName.isEmpty() || inviteCode.isEmpty()) {
        return;
    }
    emit joinRequested(inviteCode, playerName);
}

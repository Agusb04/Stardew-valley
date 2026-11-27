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
    nameInput->setFixedSize(480, 100);
    codeInput->setFixedSize(480, 100);

    QPixmap buttonsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    SpriteUtils::ButtonStateRects joinRects = SpriteUtils::getLobbyButtonRects(1);  // Fila 1

    joinButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, joinRects.normal, joinRects.hover,
                                  joinRects.pressed, joinRects.disabled, this);
    joinButton->setFixedSize(220, 152);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);

    mainLayout->addStretch(1);

    QVBoxLayout* centerLayout = new QVBoxLayout();
    centerLayout->setSpacing(20);
    centerLayout->addWidget(nameInput, 0, Qt::AlignCenter);
    centerLayout->addWidget(codeInput, 0, Qt::AlignCenter);
    centerLayout->addWidget(joinButton, 0, Qt::AlignCenter);

    mainLayout->addLayout(centerLayout);
    addBackButtonToLayout(mainLayout, ScreenType::MainMenu);
    mainLayout->addStretch(1);

    connect(joinButton, &QPushButton::clicked, this, &LobbyScreen::joinGame);
    connect(codeInput, &QLineEdit::returnPressed, this, &LobbyScreen::joinGame);
}

void LobbyScreen::onEnter() {
    emit refreshRequested();
    nameInput->setFocus(Qt::OtherFocusReason);
}

void LobbyScreen::setGames(const std::vector<GameInfo>&) {
    // La lista de partidas activas se quitó de esta pantalla: el ingreso es por código.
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

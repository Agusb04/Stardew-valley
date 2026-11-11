#include "LobbyScreen.h"

#include <QDebug>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteLineEdit.h"
#include "ui/utils/SpriteUtils.h"

LobbyScreen::LobbyScreen(QWidget* parent): BaseScreen(parent) {
    setBackgroundImage(UIPaths::SETTINGS_BG);


    codeInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, this);

    // Configuración para poder escribir cómodamente
    codeInput->setPlaceholderText("CÓDIGO");
    codeInput->setMaxLength(10);
    codeInput->setAlignment(Qt::AlignCenter);
    codeInput->setFocusPolicy(Qt::StrongFocus);


    QPixmap buttonsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    SpriteUtils::ButtonStateRects joinRects =
            SpriteUtils::getGrid3x4Rects(buttonsSheet, 1);  // Fila 1

    joinButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, joinRects.normal, joinRects.hover,
                                  joinRects.pressed, joinRects.disabled, this);
    joinButton->setFixedSize(290, 58);

    // 4. Layout Central (Centra el input y el botón en pantalla)
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);

    mainLayout->addStretch(2);

    QVBoxLayout* centerLayout = new QVBoxLayout();
    centerLayout->setSpacing(20);
    centerLayout->addWidget(codeInput, 0, Qt::AlignCenter);
    centerLayout->addWidget(joinButton, 0, Qt::AlignCenter);

    mainLayout->addLayout(centerLayout);
    mainLayout->addStretch(2);


    addBackButtonToLayout(mainLayout, ScreenType::MainMenu);


    connect(joinButton, &QPushButton::clicked, this, &LobbyScreen::joinGame);


    connect(codeInput, &QLineEdit::returnPressed, this, &LobbyScreen::joinGame);
}

void LobbyScreen::joinGame() {
    // Obtener el texto que escribió el usuario sin espacios extras
    QString roomCode = codeInput->text().trimmed();

    if (roomCode.isEmpty()) {
        // Muestra el sprite rojo/resaltado de error si no escribió nada
        codeInput->setErrorState(true);
        return;
    }

    // Quitar estado de error si el código es válido
    codeInput->setErrorState(false);

    qDebug() << "Uniéndose a la sala con el código:" << roomCode;
}

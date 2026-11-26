#include "VictoryScreen.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QProcess>
#include <QSize>
#include <QVBoxLayout>
#include <algorithm>

#include "client/audio/AudioManager.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteUtils.h"

VictoryScreen::VictoryScreen(AudioManager& audioManager, QWidget* parent):
        BaseScreen(parent, &audioManager) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);
    mainLayout->addStretch();

    // 3. Logo con escalado proporcional
    QLabel* logo = new QLabel(this);
    QPixmap logoPixmap(UIPaths::VICTORY_TEXT);
    logo->setPixmap(logoPixmap.scaled(440, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);

    congratsLabel = new QLabel("¡Felicitaciones! Completaste el juego.", this);
    congratsLabel->setAlignment(Qt::AlignCenter);
    congratsLabel->setStyleSheet("color: #ffe9a8; font: bold 22px 'Sans';");

    statsLabel = new QLabel(this);
    statsLabel->setAlignment(Qt::AlignCenter);
    statsLabel->setStyleSheet("color: white; font: 16px 'Sans';");

    // 4. Spritesheets cargadas centralizadamente con transparencia
    QPixmap mainButtonsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);

    SpriteUtils::ButtonStateRects newGameRects = SpriteUtils::getGrid3x5Rects(mainButtonsSheet, 0);
    SpriteUtils::ButtonStateRects exitRects = SpriteUtils::getGrid3x5Rects(mainButtonsSheet, 2);

    // 5. Instanciar SpriteButtons
    newGameButton =
            new SpriteButton(UIPaths::LOBBY_BUTTONS, newGameRects.normal, newGameRects.hover,
                             newGameRects.pressed, newGameRects.disabled, this);
    exitButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, exitRects.normal, exitRects.hover,
                                  exitRects.pressed, exitRects.disabled, this);

    // Tamaños para comportarse adecuadamente en pantalla completa
    const QSize minBtnSize(220, 44);
    const QSize maxBtnSize(350, 70);

    auto configureBtn = [&](SpriteButton* btn) {
        btn->setMinimumSize(minBtnSize);
        btn->setMaximumSize(maxBtnSize);
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    };

    configureBtn(newGameButton);
    configureBtn(exitButton);

    // 6. Armado de la Interfaz
    mainLayout->addStretch(1);
    mainLayout->addWidget(logo, 0, Qt::AlignCenter);
    mainLayout->addWidget(congratsLabel, 0, Qt::AlignCenter);
    mainLayout->addWidget(statsLabel, 0, Qt::AlignCenter);
    mainLayout->addStretch(1);

    mainLayout->addWidget(newGameButton, 0, Qt::AlignCenter);
    mainLayout->addWidget(exitButton, 0, Qt::AlignCenter);

    mainLayout->addStretch(2);

    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->setContentsMargins(0, 0, 10, 10);
    bottomLayout->addStretch();

    mainLayout->addLayout(bottomLayout);

    // 7. Conexiones de Eventos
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
    statsLabel->setText(QString("Día %1  ·  Tiempo jugado: %2h %3m")
                                .arg(day)
                                .arg(totalMinutes / 60)
                                .arg(totalMinutes % 60));
}

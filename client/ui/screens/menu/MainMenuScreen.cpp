#include "MainMenuScreen.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QProcess>
#include <QRect>
#include <QSize>
#include <QStringList>
#include <QVBoxLayout>

#include "client/audio/AudioManager.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteUtils.h"

MainMenuScreen::MainMenuScreen(AudioManager& audioManager, QWidget* parent):
        BaseScreen(parent, &audioManager) {
    // 1. Fondo de la pantalla
    QPixmap bg(UIPaths::MAIN_MENU_BG);
    QPixmap dayBackground = bg.copy(0, 0, bg.width(), bg.height() / 2);
    setBackgroundPixmap(dayBackground);

    // 2. Configuración de Layout Principal
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 40, 20, 30);
    mainLayout->setSpacing(15);

    // 3. Logo con escalado proporcional
    QLabel* logo = new QLabel(this);
    QPixmap logoPixmap(UIPaths::LOGO);
    logo->setPixmap(logoPixmap.scaled(440, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);

    // 4. Spritesheets cargadas centralizadamente con transparencia
    QPixmap mainButtonsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    QPixmap settingsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::SETTINGS_BUTTON);

    SpriteUtils::ButtonStateRects newGameRects = SpriteUtils::getGrid3x5Rects(mainButtonsSheet, 0);
    SpriteUtils::ButtonStateRects lobbyRects = SpriteUtils::getGrid3x5Rects(mainButtonsSheet, 1);
    SpriteUtils::ButtonStateRects exitRects = SpriteUtils::getGrid3x5Rects(mainButtonsSheet, 2);
    SpriteUtils::ButtonStateRects editorRects = SpriteUtils::getGrid3x5Rects(mainButtonsSheet, 3);
    SpriteUtils::ButtonStateRects resumeRects = SpriteUtils::getGrid3x5Rects(mainButtonsSheet, 4);

    SpriteUtils::ButtonStateRects settingsRects = SpriteUtils::getGrid2x2Rects(settingsSheet);

    // 5. Instanciar SpriteButtons
    newGameButton =
            new SpriteButton(UIPaths::LOBBY_BUTTONS, newGameRects.normal, newGameRects.hover,
                             newGameRects.pressed, newGameRects.disabled, this);
    lobbyButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, lobbyRects.normal, lobbyRects.hover,
                                   lobbyRects.pressed, lobbyRects.disabled, this);
    editorButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, editorRects.normal, editorRects.hover,
                                    editorRects.pressed, editorRects.disabled, this);
    resumeButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, resumeRects.normal, resumeRects.hover,
                                    resumeRects.pressed, resumeRects.disabled, this);
    exitButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, exitRects.normal, exitRects.hover,
                                  exitRects.pressed, exitRects.disabled, this);

    settingsButton =
            new SpriteButton(UIPaths::SETTINGS_BUTTON, settingsRects.normal, settingsRects.hover,
                             settingsRects.pressed, settingsRects.disabled, this);

    // Tamaños para comportarse adecuadamente en pantalla completa
    const QSize minBtnSize(220, 44);
    const QSize maxBtnSize(350, 70);

    auto configureBtn = [&](SpriteButton* btn) {
        btn->setMinimumSize(minBtnSize);
        btn->setMaximumSize(maxBtnSize);
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    };

    configureBtn(newGameButton);
    configureBtn(lobbyButton);
    configureBtn(editorButton);
    configureBtn(resumeButton);
    configureBtn(exitButton);

    settingsButton->setFixedSize(56, 56);

    // 6. Armado de la Interfaz
    mainLayout->addStretch(1);
    mainLayout->addWidget(logo, 0, Qt::AlignCenter);
    mainLayout->addStretch(1);

    mainLayout->addWidget(newGameButton, 0, Qt::AlignCenter);
    mainLayout->addWidget(lobbyButton, 0, Qt::AlignCenter);
    mainLayout->addWidget(editorButton, 0, Qt::AlignCenter);
    mainLayout->addWidget(resumeButton, 0, Qt::AlignCenter);
    mainLayout->addWidget(exitButton, 0, Qt::AlignCenter);

    mainLayout->addStretch(2);

    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->setContentsMargins(0, 0, 10, 10);
    bottomLayout->addStretch();
    bottomLayout->addWidget(settingsButton);

    mainLayout->addLayout(bottomLayout);

    // 7. Conexiones de Eventos
    connect(newGameButton, &QPushButton::clicked, this, &MainMenuScreen::newGame);
    connect(lobbyButton, &QPushButton::clicked, this, &MainMenuScreen::showLobby);
    connect(editorButton, &QPushButton::clicked, this, &MainMenuScreen::openEditor);
    connect(resumeButton, &QPushButton::clicked, this, &MainMenuScreen::resumeGame);
    connect(exitButton, &QPushButton::clicked, this, &MainMenuScreen::exitApp);
    connect(settingsButton, &QPushButton::clicked, this, &MainMenuScreen::showSettings);
}

void MainMenuScreen::newGame() {
    playUiClick();
    emit requestScreenChange(ScreenType::CreateGame);
}

void MainMenuScreen::showLobby() {
    playUiClick();
    emit requestScreenChange(ScreenType::Lobby);
}

void MainMenuScreen::resumeGame() { emit requestScreenChange(ScreenType::ResumeGame); }

void MainMenuScreen::openEditor() {
    playUiClick();
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString editorPath = appDir + QStringLiteral("/taller_editor");
    if (!QFileInfo::exists(editorPath)) {
        QMessageBox::warning(this, QStringLiteral("Stardew Valley"),
                             QStringLiteral("No se encontró el editor en:\n%1").arg(editorPath));
        return;
    }
    if (!QProcess::startDetached(editorPath, QStringList(), appDir)) {
        QMessageBox::warning(this, QStringLiteral("Stardew Valley"),
                             QStringLiteral("No se pudo iniciar el editor."));
    }
}

void MainMenuScreen::showSettings() {
    playUiClick();
    emit requestScreenChange(ScreenType::Settings);
}

void MainMenuScreen::exitApp() {
    playUiClick();
    emit requestExitApp();
}

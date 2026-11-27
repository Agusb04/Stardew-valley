#include "MainMenuScreen.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QProcess>
#include <QRect>
#include <QResizeEvent>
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
    QPixmap settingsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::SETTINGS_BUTTON);

    SpriteUtils::ButtonStateRects newGameRects = SpriteUtils::getLobbyButtonRects(0);  // NEW
    SpriteUtils::ButtonStateRects resumeRects = SpriteUtils::getLobbyButtonRects(1);   // LOAD
    SpriteUtils::ButtonStateRects lobbyRects = SpriteUtils::getLobbyButtonRects(2);    // CO-OP
    SpriteUtils::ButtonStateRects exitRects = SpriteUtils::getLobbyButtonRects(3);     // EXIT
    SpriteUtils::ButtonStateRects editorRects = SpriteUtils::getLobbyButtonRects(4);   // CREATE MAP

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

    // Los botones del LobbyButtons.png traen el texto dentro del sprite: mantienen su
    // proporción para no deformar las letras.
    auto configureBtn = [&](SpriteButton* btn) { btn->setFixedSize(220, 152); };

    configureBtn(newGameButton);
    configureBtn(lobbyButton);
    configureBtn(resumeButton);
    configureBtn(exitButton);
    configureBtn(editorButton);

    settingsButton->setFixedSize(90, 90);
    settingsButton->setToolTip("Configuración");

    // 6. Armado de la Interfaz
    mainLayout->addStretch(1);
    mainLayout->addWidget(logo, 0, Qt::AlignCenter);
    mainLayout->addStretch(1);

    auto* buttonsRow = new QHBoxLayout();
    // Los sprites tienen margen transparente a los lados: un spacing negativo compensa ese
    // margen y deja los botones visualmente juntos sin achicarlos ni recortarlos.
    buttonsRow->setSpacing(-12);
    buttonsRow->addWidget(newGameButton, 0, Qt::AlignCenter);
    buttonsRow->addWidget(resumeButton, 0, Qt::AlignCenter);
    buttonsRow->addWidget(lobbyButton, 0, Qt::AlignCenter);
    buttonsRow->addWidget(editorButton, 0, Qt::AlignCenter);
    buttonsRow->addWidget(exitButton, 0, Qt::AlignCenter);
    mainLayout->addLayout(buttonsRow);

    mainLayout->addStretch(2);

    // El botón de Settings se ubica en resizeEvent como overlay abajo a la derecha, para que
    // nunca quede fuera de pantalla por el stretch del layout.

    // 7. Conexiones de Eventos
    connect(newGameButton, &QPushButton::clicked, this, &MainMenuScreen::newGame);
    connect(lobbyButton, &QPushButton::clicked, this, &MainMenuScreen::showLobby);
    connect(editorButton, &QPushButton::clicked, this, &MainMenuScreen::openEditor);
    connect(resumeButton, &QPushButton::clicked, this, &MainMenuScreen::resumeGame);
    connect(exitButton, &QPushButton::clicked, this, &MainMenuScreen::exitApp);
    connect(settingsButton, &QPushButton::clicked, this, &MainMenuScreen::showSettings);
    positionSettingsButton();
}

void MainMenuScreen::positionSettingsButton() {
    if (settingsButton == nullptr) {
        return;
    }
    settingsButton->setGeometry(width() - settingsButton->width() - 20,
                                height() - settingsButton->height() - 20, settingsButton->width(),
                                settingsButton->height());
    settingsButton->raise();
}

void MainMenuScreen::resizeEvent(QResizeEvent* event) {
    BaseScreen::resizeEvent(event);
    positionSettingsButton();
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

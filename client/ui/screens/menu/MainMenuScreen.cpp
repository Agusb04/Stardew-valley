#include "MainMenuScreen.h"

#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QPixmap>
#include <QRect>
#include <QSize>
#include <QVBoxLayout>

#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteUtils.h"

namespace {

const QString MAIN_BUTTONS_IMAGE = "assets/Menu/LobbyButtons.png";
const QString SETTINGS_BUTTON_IMAGE = "assets/Menu/SettingsButton.png";

// Carga la hoja de sprites y vuelve transparente el fondo negro (RGB 0,0,0)
QPixmap loadSheetWithColorKey(const QString& path) {
    QImage image(path);
    image = image.convertToFormat(QImage::Format_ARGB32);

    // Remueve el fondo negro convirtiéndolo en canal Alfa transparente[cite: 4]
    QImage mask = image.createMaskFromColor(qRgb(0, 0, 0), Qt::MaskOutColor);
    image.setAlphaChannel(mask);

    return QPixmap::fromImage(image);
}

}  // namespace

MainMenuScreen::MainMenuScreen(QWidget* parent): BaseScreen(parent) {
    // 1. Fondo de la pantalla (Mitad superior del mapa)
    QPixmap bg("assets/Menu/Background.png");
    QPixmap dayBackground = bg.copy(0, 0, bg.width(), bg.height() / 2);
    setBackgroundPixmap(dayBackground);

    // 2. Configuración de Layout Principal
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 30, 0, 20);  // Margen superior e inferior
    mainLayout->setSpacing(10);                    // Espaciado controlado entre elementos

    // 3. Logo con escalado proporcional
    QLabel* logo = new QLabel(this);
    QPixmap logoPixmap("assets/Menu/Logo.png");
    logo->setPixmap(logoPixmap.scaled(440, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);

    // 4. Cargar Spritesheets procesadas con Color Key[cite: 4]
    QPixmap mainButtonsSheet = loadSheetWithColorKey(MAIN_BUTTONS_IMAGE);
    QPixmap settingsSheet = loadSheetWithColorKey(SETTINGS_BUTTON_IMAGE);

    // Recortes según fila (Grilla 3x4)[cite: 73]
    SpriteUtils::ButtonStateRects newGameRects =
            SpriteUtils::getGrid3x4Rects(mainButtonsSheet, 0);  // Fila 0: Nueva Partida
    SpriteUtils::ButtonStateRects lobbyRects =
            SpriteUtils::getGrid3x4Rects(mainButtonsSheet, 1);  // Fila 1: Unirse a Partida
    SpriteUtils::ButtonStateRects exitRects =
            SpriteUtils::getGrid3x4Rects(mainButtonsSheet, 2);  // Fila 2: Salir
    SpriteUtils::ButtonStateRects editorRects =
            SpriteUtils::getGrid3x4Rects(mainButtonsSheet, 3);  // Fila 3: Editor

    SpriteUtils::ButtonStateRects settingsRects = SpriteUtils::getGrid2x2Rects(settingsSheet);

    // 5. Instanciar SpriteButtons
    newGameButton = new SpriteButton(MAIN_BUTTONS_IMAGE, newGameRects.normal, newGameRects.hover,
                                     newGameRects.pressed, newGameRects.disabled, this);
    lobbyButton = new SpriteButton(MAIN_BUTTONS_IMAGE, lobbyRects.normal, lobbyRects.hover,
                                   lobbyRects.pressed, lobbyRects.disabled, this);
    editorButton = new SpriteButton(MAIN_BUTTONS_IMAGE, editorRects.normal, editorRects.hover,
                                    editorRects.pressed, editorRects.disabled, this);
    exitButton = new SpriteButton(MAIN_BUTTONS_IMAGE, exitRects.normal, exitRects.hover,
                                  exitRects.pressed, exitRects.disabled, this);

    settingsButton =
            new SpriteButton(SETTINGS_BUTTON_IMAGE, settingsRects.normal, settingsRects.hover,
                             settingsRects.pressed, settingsRects.disabled, this);

    // Dimensiones proporcionales calculadas para no saturar 800px de alto
    const QSize mainButtonSize(290, 58);
    const QSize settingsButtonSize(56, 56);

    newGameButton->setFixedSize(mainButtonSize);
    lobbyButton->setFixedSize(mainButtonSize);
    editorButton->setFixedSize(mainButtonSize);
    exitButton->setFixedSize(mainButtonSize);
    settingsButton->setFixedSize(settingsButtonSize);

    // 6. Armado de la Interfaz
    mainLayout->addWidget(logo, 0, Qt::AlignCenter);
    mainLayout->addStretch(1);  // Espacio entre logo y botones

    // Botones alineados al centro
    mainLayout->addWidget(newGameButton, 0, Qt::AlignCenter);
    mainLayout->addWidget(lobbyButton, 0, Qt::AlignCenter);
    mainLayout->addWidget(editorButton, 0, Qt::AlignCenter);
    mainLayout->addWidget(exitButton, 0, Qt::AlignCenter);

    mainLayout->addStretch(1);  // Espacio entre botones principales y la fila de opciones

    // Fila inferior para el botón de Configuración
    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->setContentsMargins(0, 0, 25, 10);
    bottomLayout->addStretch();
    bottomLayout->addWidget(settingsButton);

    mainLayout->addLayout(bottomLayout);

    // 7. Conexiones de Eventos
    connect(newGameButton, &QPushButton::clicked, this, &MainMenuScreen::newGame);
    connect(lobbyButton, &QPushButton::clicked, this, &MainMenuScreen::showLobby);
    connect(editorButton, &QPushButton::clicked, this, &MainMenuScreen::openEditor);
    connect(exitButton, &QPushButton::clicked, this, &MainMenuScreen::exitApp);
    connect(settingsButton, &QPushButton::clicked, this, &MainMenuScreen::showSettings);
}

void MainMenuScreen::newGame() { emit requestScreenChange(ScreenType::CreateGame); }

void MainMenuScreen::showLobby() { emit requestScreenChange(ScreenType::Lobby); }

void MainMenuScreen::openEditor() {
    // emit requestScreenChange(ScreenType::Editor);
}

void MainMenuScreen::showSettings() { emit requestScreenChange(ScreenType::Settings); }

void MainMenuScreen::exitApp() { emit requestExitApp(); }
